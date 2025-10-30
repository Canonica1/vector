#pragma once

#include <algorithm>
#include <cassert>
#include <initializer_list>
#include <memory>
#include <stdexcept>
#include <utility>

namespace my {

    template<class T, class Alloc = std::allocator<T>>
    class vector {
    public:
        using allocator_type = Alloc;
        using iterator = T *;
        using const_iterator = const T *;
    private:
        T *data_ = nullptr;
        size_t sz_ = 0;
        size_t cap_ = 0;
        allocator_type alloc_{};

        using AT = std::allocator_traits<allocator_type>;

        static size_t new_capacity(size_t cur, size_t need) {
            size_t doubled = cur ? cur * 2 : 1;
            return doubled < need ? need : doubled;
        }

        static void destroy(allocator_type &a, T *first, T *last) noexcept {
            while (last != first) {
                --last;
                AT::destroy(a, last);
            }
        }

        void reallocate(size_t new_cap) {
            T *new_data = AT::allocate(alloc_, new_cap);
            size_t i = 0;

            for (; i < sz_; ++i) {
                AT::construct(alloc_, new_data + i, std::move(data_[i]));
            }

            destroy(alloc_, data_, data_ + sz_);
            if (data_) {
                AT::deallocate(alloc_, data_, cap_);
            }
            data_ = new_data;
            cap_ = new_cap;
        }

    public:
        vector() = default;

        explicit vector(size_t n, const allocator_type &a = allocator_type()) : alloc_(a) {
            if (!n) return;
            data_ = AT::allocate(alloc_, n);
            size_t i = 0;

            for (; i < n; ++i) {
                AT::construct(alloc_, data_ + i, T());
            }

            sz_ = cap_ = n;
        }

        vector(size_t n, const T &value, const allocator_type &a = allocator_type()) : alloc_(a) {
            if (!n) return;
            data_ = AT::allocate(alloc_, n);
            size_t i = 0;

            for (; i < n; ++i) {
                AT::construct(alloc_, data_ + i, value);
            }

            sz_ = cap_ = n;
        }

        vector(std::initializer_list<T> lst, const allocator_type &a = allocator_type()) : alloc_(a) {
            const size_t n = lst.size();
            if (!n) return;

            data_ = AT::allocate(alloc_, n);
            size_t i = 0;

            for (const auto &v: lst) {
                AT::construct(alloc_, data_ + i++, v);
            }

            sz_ = cap_ = n;
        }

        vector(const vector &other) : alloc_(other.alloc_) {
            if (!other.sz_) return;

            data_ = AT::allocate(alloc_, other.sz_);
            size_t i = 0;

            for (; i < other.sz_; ++i) {
                AT::construct(alloc_, data_ + i, other.data_[i]);
            }

            sz_ = cap_ = other.sz_;
        }

        vector(vector &&other) noexcept: data_(other.data_), sz_(other.sz_), cap_(other.cap_),
                                         alloc_(std::move(other.alloc_)) {
            other.data_ = nullptr;
            other.sz_ = other.cap_ = 0;
        }

        ~vector() {
            clear();
            if (data_) AT::deallocate(alloc_, data_, cap_);
        }

        vector &operator=(const vector &other) {
            if (this == &other) return *this;
            vector tmp(other);
            swap(tmp);
            return *this;
        }

        vector &operator=(vector &&other) noexcept {
            if (this == &other) return *this;
            swap(other);
            return *this;
        }

        vector &operator=(std::initializer_list<T> lst) {
            vector tmp(lst, alloc_);
            swap(tmp);
            return *this;
        }

        iterator begin() noexcept { return data_; }

        const_iterator begin() const noexcept { return data_; }

        const_iterator cbegin() const noexcept { return data_; }

        iterator end() noexcept { return data_ + sz_; }

        const_iterator end() const noexcept { return data_ + sz_; }

        const_iterator cend() const noexcept { return data_ + sz_; }

        size_t size() const noexcept { return sz_; }

        size_t capacity() const noexcept { return cap_; }

        bool empty() const noexcept { return sz_ == 0; }

        void reserve(size_t new_cap) {
            if (new_cap > cap_) reallocate(new_cap);
        }

        void shrink_to_fit() {
            if (sz_ < cap_) reallocate(sz_);
        }

        void resize(size_t n) {
            if (n < sz_) {
                destroy(alloc_, data_ + n, data_ + sz_);
                sz_ = n;
            } else if (n > sz_) {
                if (n > cap_) {
                    reallocate(n);
                }
                for (; sz_ < n; ++sz_) {
                    AT::construct(alloc_, data_ + sz_, T());
                }
            }
        }

        void resize(size_t n, const T &value) {
            if (n < sz_) {
                destroy(alloc_, data_ + n, data_ + sz_);
                sz_ = n;
            } else if (n > sz_) {
                if (n > cap_) {
                    reallocate(n);
                }
                for (; sz_ < n; ++sz_) {
                    AT::construct(alloc_, data_ + sz_, value);
                }
            }
        }

        T &operator[](size_t i) noexcept { return data_[i]; }

        const T &operator[](size_t i) const noexcept { return data_[i]; }

        T &at(size_t i) {
            if (i >= sz_) throw std::out_of_range("my::vector::at");
            return data_[i];
        }

        const T &at(size_t i) const {
            if (i >= sz_) throw std::out_of_range("my::vector::at");
            return data_[i];
        }

        T &front() { return data_[0]; }

        const T &front() const { return data_[0]; }

        T &back() { return data_[sz_ - 1]; }

        const T &back() const { return data_[sz_ - 1]; }

        T *data() noexcept { return data_; }

        const T *data() const noexcept { return data_; }

        void clear() noexcept {
            destroy(alloc_, data_, data_ + sz_);
            sz_ = 0;
        }

        void push_back(const T &v) {
            if (sz_ == cap_) {
                reallocate(new_capacity(cap_, sz_ + 1));
            }
            AT::construct(alloc_, data_ + sz_++, v);
        }

        void push_back(T &&v) {
            if (sz_ == cap_) {
                reallocate(new_capacity(cap_, sz_ + 1));
            }

            AT::construct(alloc_, data_ + sz_++, std::move(v));
        }

        template<class... Args>
        T &emplace_back(Args &&... args) {
            if (sz_ == cap_) {
                reallocate(new_capacity(cap_, sz_ + 1));
            }

            AT::construct(alloc_, data_ + sz_, std::forward<Args>(args)...);
            ++sz_;
            return back();
        }

        void pop_back() {
            --sz_;
            AT::destroy(alloc_, data_ + sz_);
        }

        iterator insert(const_iterator pos, const T &value) {
            size_t idx = static_cast<size_t>(pos - cbegin());

            if (idx == sz_) {
                push_back(value);
                return begin() + idx;
            }

            if (sz_ == cap_) {
                reallocate(new_capacity(cap_, sz_ + 1));
            }
            AT::construct(alloc_, data_ + sz_, std::move(data_[sz_ - 1]));
            for (size_t i = sz_ - 1; i > idx; --i) {
                data_[i] = std::move(data_[i - 1]);
            }
            data_[idx] = value;
            ++sz_;
            return begin() + idx;
        }

        iterator erase(const_iterator pos) {
            size_t idx = static_cast<size_t>(pos - cbegin());
            for (size_t i = idx; i + 1 < sz_; ++i) {
                data_[i] = std::move(data_[i + 1]);
            }
            AT::destroy(alloc_, data_ + (sz_ - 1));
            --sz_;
            return begin() + idx;
        }

        void swap(vector &other) noexcept {
            using std::swap;
            swap(data_, other.data_);
            swap(sz_, other.sz_);
            swap(cap_, other.cap_);
            swap(alloc_, other.alloc_);
        }
    };
}
