/**
 * @file Repository.hpp
 * @brief Generic repository pattern with RAII and smart pointers
 *
 * Based on patterns from:
 *   - "Hands-On Design Patterns with C++" (Ch. 5 - RAII, Ch. 3 - Memory)
 *   - "Software Architecture with C++" (Repository pattern)
 *   - "Expert C++" (Smart pointers, concepts)
 *
 * Translation from COBOL: Replaces indexed file I/O
 *   COBOL: READ ACCOUNT-FILE INTO ACCOUNT-RECORD
 *   C++:   auto account = repository.find(accountNumber);
 *
 * Key improvements:
 *   1. RAII - automatic resource cleanup
 *   2. Smart pointers - no manual memory management
 *   3. Result<T> - explicit error handling
 *   4. Concepts - compile-time interface constraints
 *   5. In-memory storage with optional persistence hooks
 */

#ifndef ATM_REPOSITORY_REPOSITORY_HPP
#define ATM_REPOSITORY_REPOSITORY_HPP

#include "../common/Result.hpp"
#include <unordered_map>
#include <optional>
#include <memory>
#include <shared_mutex>
#include <functional>
#include <vector>
#include <algorithm>

namespace atm {

/**
 * @brief Concept for repository key types
 */
template<typename K>
concept RepositoryKey = requires(K k) {
    { std::hash<K>{}(k) } -> std::convertible_to<std::size_t>;
    { k == k } -> std::convertible_to<bool>;
};

/**
 * @brief Concept for repository entity types
 */
template<typename T, typename K>
concept RepositoryEntity = requires(T t, K k) {
    // Entity must have a way to get its key
    requires std::is_copy_constructible_v<T>;
    requires std::is_move_constructible_v<T>;
};

/**
 * @class Repository
 * @brief Generic in-memory repository with thread-safe operations
 *
 * @tparam K Key type (e.g., AccountNumber)
 * @tparam V Value type (e.g., Account)
 * @tparam KeyExtractor Function to extract key from value
 *
 * Thread-safety: Uses shared_mutex for reader-writer locking
 *   - Multiple concurrent readers allowed
 *   - Writers have exclusive access
 *
 * COBOL Translation:
 *   - READ file -> find()
 *   - WRITE file -> insert()
 *   - REWRITE file -> update()
 *   - DELETE file -> remove()
 */
template<RepositoryKey K, typename V, typename KeyExtractor>
class Repository {
public:
    using key_type = K;
    using value_type = V;
    using reference = V&;
    using const_reference = const V&;

    /**
     * @brief Constructor with key extractor
     *
     * @param keyExtractor Function to extract key from value
     */
    explicit Repository(KeyExtractor keyExtractor)
        : keyExtractor_(std::move(keyExtractor)) {}

    /**
     * @brief Find entity by key
     *
     * COBOL: READ file-name INTO record-area KEY IS key-field
     *
     * @param key The key to search for
     * @return Optional containing the entity if found
     */
    [[nodiscard]] std::optional<V> find(const K& key) const {
        std::shared_lock lock(mutex_);
        auto it = data_.find(key);
        if (it != data_.end()) {
            return it->second;
        }
        return std::nullopt;
    }

    /**
     * @brief Find entity by key, returning Result
     *
     * @param key The key to search for
     * @return Result<V> with entity or error
     */
    [[nodiscard]] Result<V> get(const K& key) const {
        auto result = find(key);
        if (result) {
            return *result;
        }
        return Error(404, "Entity not found");
    }

    /**
     * @brief Check if entity exists
     *
     * @param key The key to check
     * @return true if exists
     */
    [[nodiscard]] bool exists(const K& key) const {
        std::shared_lock lock(mutex_);
        return data_.find(key) != data_.end();
    }

    /**
     * @brief Insert new entity
     *
     * COBOL: WRITE record-name FROM record-area
     *
     * @param value The entity to insert
     * @return Result<void> success or error if already exists
     */
    Result<void> insert(const V& value) {
        std::unique_lock lock(mutex_);
        auto key = keyExtractor_(value);

        if (data_.find(key) != data_.end()) {
            return Error(409, "Entity already exists");
        }

        data_.emplace(std::move(key), value);
        return Ok();
    }

    /**
     * @brief Insert or update entity (upsert)
     *
     * @param value The entity to insert or update
     */
    void save(const V& value) {
        std::unique_lock lock(mutex_);
        auto key = keyExtractor_(value);
        data_.insert_or_assign(std::move(key), value);
    }

    /**
     * @brief Update existing entity
     *
     * COBOL: REWRITE record-name FROM record-area
     *
     * @param value The entity with updated values
     * @return Result<void> success or error if not found
     */
    Result<void> update(const V& value) {
        std::unique_lock lock(mutex_);
        auto key = keyExtractor_(value);

        auto it = data_.find(key);
        if (it == data_.end()) {
            return Error(404, "Entity not found for update");
        }

        it->second = value;
        return Ok();
    }

    /**
     * @brief Remove entity by key
     *
     * COBOL: DELETE file-name RECORD
     *
     * @param key The key of entity to remove
     * @return Result<void> success or error if not found
     */
    Result<void> remove(const K& key) {
        std::unique_lock lock(mutex_);

        auto it = data_.find(key);
        if (it == data_.end()) {
            return Error(404, "Entity not found for deletion");
        }

        data_.erase(it);
        return Ok();
    }

    /**
     * @brief Get all entities
     *
     * @return Vector of all entities
     */
    [[nodiscard]] std::vector<V> findAll() const {
        std::shared_lock lock(mutex_);
        std::vector<V> result;
        result.reserve(data_.size());

        for (const auto& [key, value] : data_) {
            result.push_back(value);
        }

        return result;
    }

    /**
     * @brief Find entities matching predicate
     *
     * @param predicate Function returning true for matches
     * @return Vector of matching entities
     */
    template<typename Predicate>
    [[nodiscard]] std::vector<V> findWhere(Predicate&& predicate) const {
        std::shared_lock lock(mutex_);
        std::vector<V> result;

        for (const auto& [key, value] : data_) {
            if (predicate(value)) {
                result.push_back(value);
            }
        }

        return result;
    }

    /**
     * @brief Count entities
     *
     * @return Number of entities in repository
     */
    [[nodiscard]] std::size_t count() const {
        std::shared_lock lock(mutex_);
        return data_.size();
    }

    /**
     * @brief Check if repository is empty
     */
    [[nodiscard]] bool empty() const {
        std::shared_lock lock(mutex_);
        return data_.empty();
    }

    /**
     * @brief Clear all entities
     */
    void clear() {
        std::unique_lock lock(mutex_);
        data_.clear();
    }

    /**
     * @brief Atomically update entity with function
     *
     * Useful for read-modify-write operations.
     *
     * @param key The key of entity to update
     * @param updateFn Function taking V& and modifying it
     * @return Result<void>
     */
    template<typename UpdateFn>
    Result<void> atomicUpdate(const K& key, UpdateFn&& updateFn) {
        std::unique_lock lock(mutex_);

        auto it = data_.find(key);
        if (it == data_.end()) {
            return Error(404, "Entity not found");
        }

        updateFn(it->second);
        return Ok();
    }

private:
    KeyExtractor keyExtractor_;
    std::unordered_map<K, V> data_;
    mutable std::shared_mutex mutex_;  // mutable for const methods
};

/**
 * @brief Factory function to create Repository
 *
 * Usage:
 *   auto accountRepo = makeRepository<AccountNumber, Account>(
 *       [](const Account& a) { return a.number(); }
 *   );
 */
template<typename K, typename V, typename KeyExtractor>
auto makeRepository(KeyExtractor&& keyExtractor) {
    return Repository<K, V, std::decay_t<KeyExtractor>>(
        std::forward<KeyExtractor>(keyExtractor)
    );
}

} // namespace atm

#endif // ATM_REPOSITORY_REPOSITORY_HPP
