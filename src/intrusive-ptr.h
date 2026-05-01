#pragma once
#include <atomic>
#include <concepts>
#include <functional>

namespace ct {

template <typename T>
struct IntrusiveRefCounter {
  IntrusiveRefCounter() noexcept = default;

  IntrusiveRefCounter(const IntrusiveRefCounter&) noexcept
      : _ref_count(0) {}

  IntrusiveRefCounter& operator=(const IntrusiveRefCounter&) noexcept {
    return *this;
  }

  unsigned int use_count() const noexcept {
    return _ref_count.load(std::memory_order_relaxed);
  }

protected:
  ~IntrusiveRefCounter() = default;

private:
  template <typename U>
  friend void intrusive_ptr_add_ref(const IntrusiveRefCounter<U>* p) noexcept;

  template <typename U>
  friend void intrusive_ptr_release(const IntrusiveRefCounter<U>* p) noexcept;

  mutable std::atomic<unsigned int> _ref_count = 0;
};

template <class Derived>
void intrusive_ptr_add_ref(const IntrusiveRefCounter<Derived>* p) noexcept {
  p->_ref_count.fetch_add(1, std::memory_order_relaxed);
}

template <class Derived>
void intrusive_ptr_release(const IntrusiveRefCounter<Derived>* p) noexcept {
  if (p->_ref_count.fetch_sub(1, std::memory_order_relaxed) == 1) {
    delete static_cast<const Derived*>(p);
  }
}

template <typename T>
struct IntrusivePtr {
public:
  using element_type = T;

  IntrusivePtr() noexcept = default;

  IntrusivePtr(T* p, bool add_ref = true) noexcept
      : _ptr(p) {
    if (p != nullptr && add_ref) {
      intrusive_ptr_add_ref(_ptr);
    }
  }

  IntrusivePtr(const IntrusivePtr& r) {
    T* p = r.get();
    _ptr = p;
    if (p != nullptr) {
      intrusive_ptr_add_ref(_ptr);
    }
  }

  template <class Y>
    requires (std::convertible_to<Y*, T*>)
  IntrusivePtr(const IntrusivePtr<Y>& r) noexcept {
    T* p = r.get();
    _ptr = p;
    if (p != nullptr) {
      intrusive_ptr_add_ref(_ptr);
    }
  }

  IntrusivePtr(IntrusivePtr&& r) noexcept
      : _ptr(r._ptr) {
    r._ptr = nullptr;
  }

  template <class Y>
    requires (std::convertible_to<Y*, T*>)
  IntrusivePtr(IntrusivePtr<Y>&& r) noexcept
      : _ptr(r._ptr) {
    r._ptr = nullptr;
  }

  ~IntrusivePtr() {
    if (get() != nullptr) {
      intrusive_ptr_release(get());
    }
  }

  IntrusivePtr& operator=(const IntrusivePtr& r) noexcept {
    if (this != std::addressof(r)) {
      IntrusivePtr tmp(r);
      swap(tmp);
    }
    return *this;
  }

  template <class Y>
    requires (std::convertible_to<Y*, T*>)
  IntrusivePtr& operator=(const IntrusivePtr<Y>& r) noexcept {
    IntrusivePtr tmp(r);
    swap(tmp);
    return *this;
  }

  IntrusivePtr& operator=(T* r) noexcept {
    reset(r);
    return *this;
  }

  IntrusivePtr& operator=(IntrusivePtr&& r) {
    if (this != std::addressof(r)) {
      IntrusivePtr tmp(std::move(r));
      swap(tmp);
    }
    return *this;
  }

  template <class Y>
    requires (std::convertible_to<Y*, T*>)
  IntrusivePtr& operator=(IntrusivePtr<Y>&& r) {
    IntrusivePtr tmp(std::move(r));
    swap(tmp);
    return *this;
  }

  void reset() {
    IntrusivePtr tmp;
    swap(tmp);
  }

  void reset(T* r) {
    IntrusivePtr tmp(r);
    swap(tmp);
  }

  void reset(T* r, bool add_ref) {
    IntrusivePtr tmp(r, add_ref);
    swap(tmp);
  }

  T& operator*() const noexcept {
    return *get();
  }

  T* operator->() const noexcept {
    return get();
  }

  T* get() const noexcept {
    return _ptr;
  }

  T* detach() noexcept {
    T* res = _ptr;
    _ptr = nullptr;
    return res;
  }

  explicit operator bool() const noexcept {
    return get() != nullptr;
  }

  void swap(IntrusivePtr& b) noexcept {
    std::swap(_ptr, b._ptr);
  }

private:
  template <typename U>
  friend struct IntrusivePtr;

  T* _ptr = nullptr;
};

template <class T, class U>
bool operator==(const IntrusivePtr<T>& a, const IntrusivePtr<U>& b) noexcept {
  return a.get() == b.get();
}

template <class T, class U>
bool operator!=(const IntrusivePtr<T>& a, const IntrusivePtr<U>& b) noexcept {
  return a.get() != b.get();
}

template <class T, class U>
bool operator==(const IntrusivePtr<T>& a, U* b) noexcept {
  return a.get() == b;
}

template <class T, class U>
bool operator!=(const IntrusivePtr<T>& a, U* b) noexcept {
  return a.get() != b;
}

template <class T, class U>
bool operator==(T* a, const IntrusivePtr<U>& b) noexcept {
  return a == b.get();
}

template <class T, class U>
bool operator!=(T* a, const IntrusivePtr<U>& b) noexcept {
  return a != b.get();
}

template <class T>
bool operator<(const IntrusivePtr<T>& a, const IntrusivePtr<T>& b) noexcept {
  return std::less<T*>()(a.get(), b.get());
}

template <class T>
void swap(IntrusivePtr<T>& a, IntrusivePtr<T>& b) noexcept {
  a.swap(b);
}

} // namespace ct
