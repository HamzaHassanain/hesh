/**
 * @file trie.hpp
 * @brief Thread-safe Trie data structure implementation for efficient string-based lookups
 * @author Hamza Hassanain
 * @date 2025
 *
 * This file contains a comprehensive implementation of a thread-safe Trie (prefix tree)
 * data structure. The Trie is used extensively in the Hesh shell for efficient command
 * name storage, lookup, and prefix-based completion functionality.
 *
 * Key features:
 * - Generic template design supporting any value type
 * - Thread-safe operations using shared_mutex for concurrent access
 * - Memory-optimized with smart pointers and reserved capacity
 * - Complete set of operations: insert, search, remove, prefix queries
 * - Performance monitoring with memory usage calculation
 * - STL-compatible iteration with for_each functionality
 *
 * The Trie is particularly efficient for:
 * - Command name lookups: O(m) where m is command name length
 * - Tab completion: Fast prefix-based searches
 * - Command registration: Efficient insertion with duplicate detection
 * - Memory usage: Shared prefixes reduce memory overhead
 */

#pragma once

#include <memory>
#include <unordered_map>
#include <vector>
#include <string>
#include <mutex>
#include <shared_mutex>
#include <optional>
#include <functional>

namespace hh
{

    /**
     * @class Trie
     * @brief Thread-safe generic Trie data structure for efficient string storage and retrieval
     *
     * A Trie (prefix tree) is a tree-like data structure that stores strings efficiently
     * by sharing common prefixes. This implementation is thread-safe and supports any
     * value type associated with the stored keys.
     *
     * @tparam ValueType The type of values associated with stored keys
     *
     * **Performance Characteristics:**
     * - Insertion: O(m) where m is key length
     * - Search: O(m) where m is key length
     * - Deletion: O(m) where m is key length
     * - Prefix search: O(p + k) where p is prefix length, k is number of results
     * - Memory: O(ALPHABET_SIZE * N * M) worst case, but typically much better due to prefix sharing
     *
     * **Thread Safety:**
     * - Multiple concurrent readers supported
     * - Single writer with exclusive access
     * - Uses std::shared_mutex for optimal read performance
     *
     * **Use Cases in Hesh Shell:**
     * - Command registry for built-in and external commands
     * - Tab completion prefix matching
     * - Path completion in future extensions
     * - Variable name storage for shell variables
     */
    template <typename ValueType>
    class Trie
    {
    private:
        /**
         * @struct TrieNode
         * @brief Internal node structure for the Trie
         *
         * Each node represents a character in the trie and can optionally
         * store a value if it represents the end of a complete key.
         */
        struct TrieNode
        {
            /// Map from characters to child nodes
            std::unordered_map<char, std::unique_ptr<TrieNode>> children;

            /// Optional value stored at this node (present if this is end of a key)
            std::optional<ValueType> value;

            /// Flag indicating if this node represents the end of a complete key
            bool is_end_of_word = false;

            /**
             * @brief Constructor with memory optimization
             *
             * Reserves space for typical branching factor to reduce
             * memory allocations during tree growth.
             */
            TrieNode()
            {
                children.reserve(8); // Reserve space for typical branching factor
            }
        };

        /// Root node of the trie
        std::unique_ptr<TrieNode> root;

        /// Thread synchronization primitive (allows multiple readers, single writer)
        mutable std::shared_mutex mutex_;

        /// Current number of keys stored in the trie
        size_t size_;

        /**
         * @brief Recursive helper for collecting words with a given prefix
         *
         * @param node Current node in traversal
         * @param current_prefix Prefix built up to current node
         * @param results Vector to collect matching key-value pairs
         */
        void collect_words_with_prefix_impl(
            const TrieNode *node,
            const std::string &current_prefix,
            std::vector<std::pair<std::string, ValueType>> &results) const
        {
            // If this node marks end of word, add it to results
            if (node->is_end_of_word && node->value.has_value())
            {
                results.emplace_back(current_prefix, node->value.value());
            }

            // Recursively process all children
            for (const auto &[ch, child] : node->children)
            {
                collect_words_with_prefix_impl(
                    child.get(),
                    current_prefix + ch,
                    results);
            }
        }

        /**
         * @brief Recursive helper for node removal with cleanup
         *
         * @param node Current node in deletion traversal
         * @param key Key being deleted
         * @param depth Current depth in key
         * @return true if current node should be deleted by parent
         */
        bool remove_impl(TrieNode *node, const std::string &key, size_t depth)
        {
            // Base case: reached end of key
            if (depth == key.length())
            {
                if (node->is_end_of_word)
                {
                    // Mark as no longer end of word and clear value
                    node->is_end_of_word = false;
                    node->value.reset();
                    size_--;

                    // Node can be deleted if it has no children
                    return node->children.empty();
                }
                return false; // Key not found
            }

            char ch = key[depth];
            auto it = node->children.find(ch);
            if (it == node->children.end())
            {
                return false; // Key not found
            }

            // Recursively delete in child
            bool should_delete_child = remove_impl(it->second.get(), key, depth + 1);

            if (should_delete_child)
            {
                // Remove child from map
                node->children.erase(it);

                // Current node can be deleted if it's not an end of word and has no children
                return !node->is_end_of_word && node->children.empty();
            }

            return false;
        }

    public:
        /**
         * @brief Default constructor
         *
         * Creates an empty trie with a root node.
         */
        Trie() : root(std::make_unique<TrieNode>()), size_(0) {}

        // Disable copy operations (expensive for large tries)
        Trie(const Trie &) = delete;
        Trie &operator=(const Trie &) = delete;

        // Enable move operations
        Trie(Trie &&) = default;
        Trie &operator=(Trie &&) = default;

        /**
         * @brief Insert a key-value pair into the trie
         *
         * @param key The string key to insert
         * @param value The value associated with the key
         * @return true if insertion was successful, false if key already exists
         *
         * **Thread Safety:** Acquires exclusive lock
         * **Complexity:** O(m) where m is key length
         */
        bool insert(const std::string &key, const ValueType &value)
        {
            std::unique_lock<std::shared_mutex> lock(mutex_);

            TrieNode *current = root.get();

            // Traverse/create path for each character in key
            for (char ch : key)
            {
                auto &child = current->children[ch];
                if (!child)
                {
                    child = std::make_unique<TrieNode>();
                }
                current = child.get();
            }

            // Check if key already exists
            if (current->is_end_of_word)
            {
                return false; // Key already exists
            }

            // Mark as end of word and store value
            current->is_end_of_word = true;
            current->value = value;
            size_++;
            return true;
        }

        /**
         * @brief Insert or update a key-value pair
         *
         * @param key The string key
         * @param value The value to insert or update
         * @return true if key was inserted (new), false if updated (existing)
         *
         * **Thread Safety:** Acquires exclusive lock
         * **Complexity:** O(m) where m is key length
         */
        bool insert_or_update(const std::string &key, const ValueType &value)
        {
            std::unique_lock<std::shared_mutex> lock(mutex_);

            TrieNode *current = root.get();

            // Traverse/create path for each character
            for (char ch : key)
            {
                auto &child = current->children[ch];
                if (!child)
                {
                    child = std::make_unique<TrieNode>();
                }
                current = child.get();
            }

            bool is_new = !current->is_end_of_word;
            current->is_end_of_word = true;
            current->value = value;

            if (is_new)
            {
                size_++;
            }

            return is_new;
        }

        /**
         * @brief Search for a key in the trie
         *
         * @param key The string key to search for
         * @return optional containing the value if found, nullopt otherwise
         *
         * **Thread Safety:** Acquires shared lock (allows concurrent reads)
         * **Complexity:** O(m) where m is key length
         */
        std::optional<ValueType> search(const std::string &key) const
        {
            std::shared_lock<std::shared_mutex> lock(mutex_);

            const TrieNode *current = root.get();

            // Traverse path following key characters
            for (char ch : key)
            {
                auto it = current->children.find(ch);
                if (it == current->children.end())
                {
                    return std::nullopt; // Path doesn't exist
                }
                current = it->second.get();
            }

            // Check if we reached a valid end-of-word node
            if (current->is_end_of_word && current->value.has_value())
            {
                return current->value.value();
            }

            return std::nullopt;
        }

        /**
         * @brief Check if a key exists in the trie
         *
         * @param key The string key to check
         * @return true if key exists, false otherwise
         *
         * **Thread Safety:** Acquires shared lock
         * **Complexity:** O(m) where m is key length
         */
        bool contains(const std::string &key) const
        {
            return search(key).has_value();
        }

        /**
         * @brief Check if any word in the trie starts with the given prefix
         *
         * @param prefix The prefix to check
         * @return true if prefix exists, false otherwise
         *
         * **Thread Safety:** Acquires shared lock
         * **Complexity:** O(p) where p is prefix length
         */
        bool starts_with(const std::string &prefix) const
        {
            std::shared_lock<std::shared_mutex> lock(mutex_);

            const TrieNode *current = root.get();

            // Try to follow prefix path
            for (char ch : prefix)
            {
                auto it = current->children.find(ch);
                if (it == current->children.end())
                {
                    return false; // Prefix doesn't exist
                }
                current = it->second.get();
            }

            return true; // Successfully followed entire prefix
        }

        /**
         * @brief Get all words that start with the given prefix
         *
         * @param prefix The prefix to search for
         * @return vector of key-value pairs matching the prefix
         *
         * **Thread Safety:** Acquires shared lock
         * **Complexity:** O(p + k) where p is prefix length, k is number of results
         *
         * **Use Case:** Tab completion in shell - find all commands starting with typed prefix
         */
        std::vector<std::pair<std::string, ValueType>> get_words_with_prefix(const std::string &prefix) const
        {
            std::shared_lock<std::shared_mutex> lock(mutex_);

            std::vector<std::pair<std::string, ValueType>> results;
            const TrieNode *current = root.get();

            // Navigate to the prefix node
            for (char ch : prefix)
            {
                auto it = current->children.find(ch);
                if (it == current->children.end())
                {
                    return results; // Empty vector - prefix not found
                }
                current = it->second.get();
            }

            // Collect all words from this node
            collect_words_with_prefix_impl(current, prefix, results);
            return results;
        }

        /**
         * @brief Get all keys that start with the given prefix
         *
         * @param prefix The prefix to search for
         * @return vector of keys matching the prefix
         *
         * **Thread Safety:** Acquires shared lock
         * **Complexity:** O(p + k) where p is prefix length, k is number of results
         *
         * **Use Case:** Command completion - get list of command names for readline
         */
        std::vector<std::string> get_keys_with_prefix(const std::string &prefix) const
        {
            auto pairs = get_words_with_prefix(prefix);
            std::vector<std::string> keys;
            keys.reserve(pairs.size());

            for (const auto &pair : pairs)
            {
                keys.push_back(pair.first);
            }

            return keys;
        }

        /**
         * @brief Remove a key from the trie
         *
         * @param key The key to remove
         * @return true if key was removed, false if key didn't exist
         *
         * **Thread Safety:** Acquires exclusive lock
         * **Complexity:** O(m) where m is key length
         *
         * **Cleanup:** Automatically removes unused internal nodes
         */
        bool remove(const std::string &key)
        {
            std::unique_lock<std::shared_mutex> lock(mutex_);

            if (key.empty())
            {
                return false;
            }

            return remove_impl(root.get(), key, 0);
        }

        /**
         * @brief Get the number of keys in the trie
         *
         * @return size of the trie
         *
         * **Thread Safety:** Acquires shared lock
         * **Complexity:** O(1)
         */
        size_t size() const
        {
            std::shared_lock<std::shared_mutex> lock(mutex_);
            return size_;
        }

        /**
         * @brief Check if the trie is empty
         *
         * @return true if empty, false otherwise
         *
         * **Thread Safety:** Acquires shared lock
         * **Complexity:** O(1)
         */
        bool empty() const
        {
            std::shared_lock<std::shared_mutex> lock(mutex_);
            return size_ == 0;
        }

        /**
         * @brief Clear all entries from the trie
         *
         * **Thread Safety:** Acquires exclusive lock
         * **Complexity:** O(n) where n is total number of nodes
         */
        void clear()
        {
            std::unique_lock<std::shared_mutex> lock(mutex_);
            root = std::make_unique<TrieNode>();
            size_ = 0;
        }

        /**
         * @brief Apply a function to all key-value pairs in the trie
         *
         * @tparam Func Function type that accepts (const std::string&, const ValueType&)
         * @param func Function to apply to each key-value pair
         *
         * **Thread Safety:** Acquires shared lock
         * **Complexity:** O(n) where n is total number of keys
         *
         * **Use Case:** Debugging, statistics, batch operations
         */
        template <typename Func>
        void for_each(Func &&func) const
        {
            std::shared_lock<std::shared_mutex> lock(mutex_);

            std::function<void(const TrieNode *, const std::string &)> traverse =
                [&](const TrieNode *node, const std::string &current_key)
            {
                if (node->is_end_of_word && node->value.has_value())
                {
                    func(current_key, node->value.value());
                }

                for (const auto &[ch, child] : node->children)
                {
                    traverse(child.get(), current_key + ch);
                }
            };

            traverse(root.get(), "");
        }

        /**
         * @brief Get approximate memory usage statistics
         *
         * @return approximate memory usage in bytes
         *
         * **Thread Safety:** Acquires shared lock
         * **Complexity:** O(n) where n is total number of nodes
         *
         * **Use Case:** Performance monitoring, memory optimization
         */
        size_t memory_usage() const
        {
            std::shared_lock<std::shared_mutex> lock(mutex_);

            size_t usage = sizeof(Trie);

            std::function<void(const TrieNode *)> calculate =
                [&](const TrieNode *node)
            {
                usage += sizeof(TrieNode);
                usage += node->children.size() * (sizeof(char) + sizeof(std::unique_ptr<TrieNode>));
                if (node->value.has_value())
                {
                    usage += sizeof(ValueType);
                }

                for (const auto &[ch, child] : node->children)
                {
                    calculate(child.get());
                }
            };

            calculate(root.get());
            return usage;
        }
    };

} // namespace hh
