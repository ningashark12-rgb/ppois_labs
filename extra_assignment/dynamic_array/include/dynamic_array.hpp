#ifndef DYNAMIC_ARRAY_HPP
#define DYNAMIC_ARRAY_HPP

#include <cstddef>
#include <initializer_list>
#include <iostream>
#include <new>
#include <stdexcept>
#include <utility>

/**
 * Dynamic array built on a raw memory buffer.
 *
 * Invariants:
 *  1. 0 <= size_ <= capacity_
 *  2. elements live contiguously in data_[0 .. size_); the rest is raw memory
 *  3. capacity_ == 0 <=> data_ == nullptr
 *  4. capacity only changes geometrically (x2 on growth, /2 on shrink)
 */
template <typename T>
class DynamicArray {
public:
    using value_type = T;
    using size_type = std::size_t;
    using iterator = T*;
    using const_iterator = const T*;

    DynamicArray() = default;

    DynamicArray(std::initializer_list<T> init) {
        reserve(init.size());
        for (const T& v : init) push_back(v);
    }

    DynamicArray(const DynamicArray& other) {
        reserve(other.size_);
        for (size_type i = 0; i < other.size_; ++i) push_back(other.data_[i]);
    }

    DynamicArray(DynamicArray&& other) noexcept
        : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
        other.data_ = nullptr;
        other.size_ = 0;
        other.capacity_ = 0;
    }

    ~DynamicArray() { release(); }

    DynamicArray& operator=(const DynamicArray& other) {
        if (this != &other) {
            DynamicArray tmp(other);  // copy-and-swap
            swap(tmp);
        }
        return *this;
    }

    DynamicArray& operator=(DynamicArray&& other) noexcept {
        if (this != &other) {
            release();
            swap(other);
        }
        return *this;
    }

    // ---- element access ----
    T& operator[](size_type i) { return data_[i]; }
    const T& operator[](size_type i) const { return data_[i]; }

    T& at(size_type i) {
        check_index(i);
        return data_[i];
    }
    const T& at(size_type i) const {
        check_index(i);
        return data_[i];
    }

    T& front() {
        check_not_empty();
        return data_[0];
    }
    T& back() {
        check_not_empty();
        return data_[size_ - 1];
    }
    const T& front() const {
        check_not_empty();
        return data_[0];
    }
    const T& back() const {
        check_not_empty();
        return data_[size_ - 1];
    }

    // ---- capacity ----
    size_type size() const { return size_; }
    size_type capacity() const { return capacity_; }
    bool empty() const { return size_ == 0; }

    void reserve(size_type new_cap) {
        if (new_cap > capacity_) reallocate(new_cap);
    }

    void shrink_to_fit() {
        if (size_ == 0) {
            release();
        } else if (capacity_ > size_) {
            reallocate(size_);
        }
    }

    // ---- modifiers ----
    void push_back(const T& value) {
        T tmp(value);  // safe even if value refers into this array
        if (size_ == capacity_) reallocate(capacity_ == 0 ? 1 : capacity_ * 2);
        new (data_ + size_) T(std::move(tmp));
        ++size_;
    }

    void pop_back() {
        check_not_empty();
        data_[size_ - 1].~T();
        --size_;
        maybe_shrink();
    }

    void insert(size_type index, const T& value) {
        if (index > size_) throw std::out_of_range("DynamicArray::insert: index out of range");
        T tmp(value);
        if (size_ == capacity_) reallocate(capacity_ == 0 ? 1 : capacity_ * 2);
        if (index == size_) {
            new (data_ + size_) T(std::move(tmp));
        } else {
            new (data_ + size_) T(std::move(data_[size_ - 1]));
            for (size_type j = size_ - 1; j > index; --j) data_[j] = std::move(data_[j - 1]);
            data_[index] = std::move(tmp);
        }
        ++size_;
    }

    void erase(size_type index) {
        check_index(index);
        for (size_type j = index; j + 1 < size_; ++j) data_[j] = std::move(data_[j + 1]);
        data_[size_ - 1].~T();
        --size_;
        maybe_shrink();
    }

    void clear() {
        destroy_all();
        size_ = 0;
    }

    void swap(DynamicArray& other) noexcept {
        std::swap(data_, other.data_);
        std::swap(size_, other.size_);
        std::swap(capacity_, other.capacity_);
    }

    // ---- iterators ----
    iterator begin() { return data_; }
    iterator end() { return data_ + size_; }
    const_iterator begin() const { return data_; }
    const_iterator end() const { return data_ + size_; }

    // ---- comparison ----
    bool operator==(const DynamicArray& other) const {
        if (size_ != other.size_) return false;
        for (size_type i = 0; i < size_; ++i) {
            if (!(data_[i] == other.data_[i])) return false;
        }
        return true;
    }
    bool operator!=(const DynamicArray& other) const { return !(*this == other); }

    friend std::ostream& operator<<(std::ostream& os, const DynamicArray& a) {
        os << '[';
        for (size_type i = 0; i < a.size_; ++i) {
            if (i) os << ", ";
            os << a.data_[i];
        }
        return os << ']';
    }

private:
    T* data_ = nullptr;
    size_type size_ = 0;
    size_type capacity_ = 0;

    static constexpr size_type kMinShrinkCapacity = 4;

    void check_index(size_type i) const {
        if (i >= size_) throw std::out_of_range("DynamicArray: index out of range");
    }
    void check_not_empty() const {
        if (size_ == 0) throw std::out_of_range("DynamicArray: array is empty");
    }

    void destroy_all() {
        for (size_type i = 0; i < size_; ++i) data_[i].~T();
    }

    void release() {
        destroy_all();
        ::operator delete(data_);
        data_ = nullptr;
        size_ = 0;
        capacity_ = 0;
    }

    void reallocate(size_type new_cap) {
        T* new_data = static_cast<T*>(::operator new(new_cap * sizeof(T)));
        for (size_type i = 0; i < size_; ++i) {
            new (new_data + i) T(std::move_if_noexcept(data_[i]));
            data_[i].~T();
        }
        ::operator delete(data_);
        data_ = new_data;
        capacity_ = new_cap;
    }

    // Shrink by half when only a quarter is used (avoids resize thrashing).
    void maybe_shrink() {
        if (capacity_ > kMinShrinkCapacity && size_ <= capacity_ / 4) reallocate(capacity_ / 2);
    }
};

#endif  // DYNAMIC_ARRAY_HPP
