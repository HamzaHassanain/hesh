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

    template <typename ValueType>
    class Trie
    {
    private:
        struct TrieNode
        {
            std::unordered_map<char, std::unique_ptr<TrieNode>> children;
            std::optional<ValueType> value;
            bool is_end_of_word = false;

            // Memory optimization: reserve space for common characters
            TrieNode()
            {
                children.reserve(8); // Reserve space for typical branching factor
            }
        };

        std::unique_ptr<TrieNode> root;
        mutable std::shared_mutex mutex_; // Allows multiple readers, single writer
        size_t size_;

        // Helper function for recursive operations (not thread-safe on its own)
        void collect_words_with_prefix_impl(
            const TrieNode *node,
            const std::string &current_prefix,
            std::vector<std::pair<std::string, ValueType>> &results) const
        {
            if (node->is_end_of_word && node->value.has_value())
            {
                results.emplace_back(current_prefix, node->value.value());
            }

            for (const auto &[ch, child] : node->children)
            {
                collect_words_with_prefix_impl(
                    child.get(),
                    current_prefix + ch,
                    results);
            }
        }

        // Helper for deletion (returns true if node should be deleted)
        bool remove_impl(TrieNode *node, const std::string &key, size_t depth)
        {
            if (depth == key.length())
            {
                if (node->is_end_of_word)
                {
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

            bool should_delete_child = remove_impl(it->second.get(), key, depth + 1);

            if (should_delete_child)
            {
                node->children.erase(it);
                // Current node can be deleted if it's not an end of word and has no children
                return !node->is_end_of_word && node->children.empty();
            }

            return false;
        }

    public:
        Trie() : root(std::make_unique<TrieNode>()), size_(0) {}

        // Disable copy constructor and assignment (expensive for large tries)
        Trie(const Trie &) = delete;
        Trie &operator=(const Trie &) = delete;

        // Enable move constructor and assignment
        Trie(Trie &&) = default;
        Trie &operator=(Trie &&) = default;

        /**
         * Insert a key-value pair into the trie
         * @param key The string key to insert
         * @param value The value associated with the key
         * @return true if insertion was successful, false if key already exists
         */
        bool insert(const std::string &key, const ValueType &value)
        {
            std::unique_lock<std::shared_mutex> lock(mutex_);

            TrieNode *current = root.get();

            for (char ch : key)
            {
                auto &child = current->children[ch];
                if (!child)
                {
                    child = std::make_unique<TrieNode>();
                }
                current = child.get();
            }

            if (current->is_end_of_word)
            {
                return false; // Key already exists
            }

            current->is_end_of_word = true;
            current->value = value;
            size_++;
            return true;
        }

        /**
         * Insert or update a key-value pair
         * @param key The string key
         * @param value The value to insert or update
         * @return true if key was inserted (new), false if updated (existing)
         */
        bool insert_or_update(const std::string &key, const ValueType &value)
        {
            std::unique_lock<std::shared_mutex> lock(mutex_);

            TrieNode *current = root.get();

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
         * Search for a key in the trie
         * @param key The string key to search for
         * @return optional containing the value if found, nullopt otherwise
         */
        std::optional<ValueType> search(const std::string &key) const
        {
            std::shared_lock<std::shared_mutex> lock(mutex_);

            const TrieNode *current = root.get();

            for (char ch : key)
            {
                auto it = current->children.find(ch);
                if (it == current->children.end())
                {
                    return std::nullopt;
                }
                current = it->second.get();
            }

            if (current->is_end_of_word && current->value.has_value())
            {
                return current->value.value();
            }

            return std::nullopt;
        }

        /**
         * Check if a key exists in the trie
         * @param key The string key to check
         * @return true if key exists, false otherwise
         */
        bool contains(const std::string &key) const
        {
            return search(key).has_value();
        }

        /**
         * Check if any word in the trie starts with the given prefix
         * @param prefix The prefix to check
         * @return true if prefix exists, false otherwise
         */
        bool starts_with(const std::string &prefix) const
        {
            std::shared_lock<std::shared_mutex> lock(mutex_);

            const TrieNode *current = root.get();

            for (char ch : prefix)
            {
                auto it = current->children.find(ch);
                if (it == current->children.end())
                {
                    return false;
                }
                current = it->second.get();
            }

            return true;
        }

        /**
         * Get all words that start with the given prefix
         * @param prefix The prefix to search for
         * @return vector of key-value pairs matching the prefix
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
         * Get all keys that start with the given prefix
         * @param prefix The prefix to search for
         * @return vector of keys matching the prefix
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
         * Remove a key from the trie
         * @param key The key to remove
         * @return true if key was removed, false if key didn't exist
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
         * Get the number of keys in the trie
         * @return size of the trie
         */
        size_t size() const
        {
            std::shared_lock<std::shared_mutex> lock(mutex_);
            return size_;
        }

        /**
         * Check if the trie is empty
         * @return true if empty, false otherwise
         */
        bool empty() const
        {
            std::shared_lock<std::shared_mutex> lock(mutex_);
            return size_ == 0;
        }

        /**
         * Clear all entries from the trie
         */
        void clear()
        {
            std::unique_lock<std::shared_mutex> lock(mutex_);
            root = std::make_unique<TrieNode>();
            size_ = 0;
        }

        /**
         * Apply a function to all key-value pairs in the trie
         * @param func Function to apply (should accept const std::string& key, const ValueType& value)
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
         * Get memory usage statistics
         * @return approximate memory usage in bytes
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
