#ifndef SJTU_DEQUE_HPP
#define SJTU_DEQUE_HPP

#include "exceptions.hpp"

#include <cstddef>
#include <cmath>

namespace sjtu {

template <class T> class deque {
private:
  struct Block {
    T *data;
    size_t capacity;
    size_t size;
    size_t front;
    Block *prev, *next;

    Block(size_t cap = 0)
      : capacity(cap), size(0), front(0), prev(nullptr), next(nullptr) {
        if (cap) data = (T*)::operator new(sizeof(T) * cap);
        else data = nullptr;
      }

    ~Block() {
      if (!data) return ;
      for (size_t i = 0 ; i < size ; i++) {
        (data + ((front + i) % capacity))->~T();
      }
      ::operator delete(data);
    }

    void push_back(const T &value) {
      size_t pos = (front + size) % capacity;
      new (data + pos) T(value);
      size++;
    }

    void push_front(const T &value) {
      front = (front + capacity - 1) % capacity;
      new (data + front) T(value);
      size++;
    }

    void pop_back() {
      size_t pos = (front + size - 1) % capacity;
      (data + pos)->~T();
      size--;
    }

    void pop_front() {
      (data + front)->~T();
      front = (front + 1) % capacity;
      size--;
    }

    T &get(size_t idx) {
      return data[(front + idx) % capacity];
    }

    const T &get(size_t idx) const {
      return data[(front + idx) % capacity];
    }
  };

  Block *head, *tail;
  size_t total_size;
  size_t fit_size;
  
  size_t clac_size() const {
    return static_cast<size_t>(std::sqrt(total_size + 1)) + 8;
  }

  void split_block(Block *block) {
    size_t half = (block->size + 1) >> 1;
    Block *new_block = new Block(fit_size);

    new_block->next = block->next;
    new_block->prev = block;
    block->next->prev = new_block;
    block->next = new_block;

    for (size_t i = half ; i < block->size ; i++) {
      new_block->push_back(block->get(i));
    }

    for (size_t i = half ; i< block->size ; i++) {
      (block->data  + ((block->front + i) % block->capacity))->~T();
    }

    block->size = half;
  }

  void merge_block(Block* a, Block* b) {
    for (size_t i = 0 ; i < b->size ; i++) {
      a->push_back(b->get(i));
    }

    a->next = b->next;
    b->next->prev = a;
    delete b;
  }

  void maintain() {
    fit_size = clac_size();

    Block* cur = head->next;

    while (cur != tail) {
      if (cur->size > (fit_size << 1)) {
        split_block(cur);
      }
      cur = cur->next;
    }

    cur = head->next;
    while (cur != tail && cur->next != tail) {
      if (cur->size + cur->next->size < fit_size) {
        merge_block(cur, cur->next);
      }
      else {
        cur = cur->next;
      }
    }
  }
  
public:
  class const_iterator;
  class iterator {
  private:
    /**
     * add data members.
     * just add whatever you want.
     */
    Block* block;
    size_t index;
    deque* container;

  public:
    /**
     * return a new iterator which points to the n-next element.
     * if there are not enough elements, the behaviour is undefined.
     * same for operator-.
     */
    iterator(Block* b = nullptr,
             size_t i = 0,
             deque* c = nullptr)
            : block(b), index(i), container(c) {}
    iterator operator+(const int &n) const {
      if (!container) 
        throw container_is_empty();
      iterator it = *this;
      return it += n;
      
    }
    iterator operator-(const int &n) const {
      if (!container) 
        throw container_is_empty();
      iterator it = *this;
      return it -= n;
    }

    /**
     * return the distance between two iterators.
     * if they point to different vectors, throw
     * invaild_iterator.
     */
    int operator-(const iterator &rhs) const {
      if (container != rhs.container)
        throw invalid_iterator();
      if (*this == rhs) return 0;
      int dist = 0;
      iterator tmp = rhs;

      if (tmp == *this) return 0;

      if (tmp.block == block) {
        return static_cast<int>(index) - static_cast<int>(rhs.index);
      }

      // 向后扫描
      while (tmp.block != container->tail) {
        if (tmp.block == block)
          return dist + static_cast<int>(index) - static_cast<int>(tmp.index);

        dist += tmp.block->size - tmp.index;
        tmp.block = tmp.block->next;
        tmp.index = 0;
      }

      // 向前扫描
      dist = 0;
      tmp = rhs;
      while (tmp.block != container->head) {
        if (tmp.block == block)
          return dist + static_cast<int>(index) - static_cast<int>(tmp.index);

        tmp.block = tmp.block->prev;
        dist -= tmp.block->size;
        tmp.index = 0;
      }

      throw invalid_iterator();
    }
    iterator &operator+=(const int &n) {
      if(!container)
        throw container_is_empty();
      if (n >= 0) {
        int remain = n;
        while (remain > 0) {
          if (block == container->tail)
            throw invalid_iterator();

          size_t rest = block->size - index;
          if (remain < static_cast<int>(rest)) {
            index += remain;
            return *this;
          }
          remain -= rest;
          block = block->next;
          index = 0;
        }
      } 
      else {
        int remain = -n;
        while (remain > 0) {
          if (block == container->head)
            throw invalid_iterator();

          if (remain <= static_cast<int>(index)) {
            index -= remain;
            return *this;
          }
          remain -= index;
          block = block->prev;
          index = block->size;
        }
      }
      return *this;  
    }
    iterator &operator-=(const int &n) {
      return *this += (-n);
    }

    /**
     * iter++
     */
    iterator operator++(int) {
      iterator tmp = *this;
      ++(*this);
      return tmp;
    }
    /**
     * ++iter
     */
    iterator &operator++() {
      if (!container)
        throw container_is_empty();
      if(block == container->tail)
        throw invalid_iterator();
      ++index;
      if (index == block->size) {
        block = block->next;
        index = 0;
      }
      return *this;
    }
    /**
     * iter--
     */
    iterator operator--(int) {
      iterator tmp = *this;
      --(*this);
      return tmp;
    }
    /**
     * --iter
     */
    iterator &operator--() {
      if (!container)
        throw container_is_empty();

      if (block == container->tail) {
        block = container->tail->prev;
        index = block->size - 1;
        return *this;
      }

      if (index > 0) {
        --index;
      } 
      else {
        block = block->prev;
        if (block == container->head)
          throw invalid_iterator();
        index = block->size - 1;
      }
      return *this;
    }

    /**
     * *it
     */
    T &operator*() const {
      if (!container)
        throw container_is_empty();
      if (block == container->tail)
        throw invalid_iterator();
      return block->get(index);
    }
    /**
     * it->field
     */
    T *operator->() const noexcept {
      return &(block->get(index));
    }

    /**
     * check whether two iterators are the same (pointing to the same
     * memory).
     */
    bool operator==(const iterator &rhs) const {
      return container == rhs.container &&
             block == rhs.block &&
             index == rhs.index;
    }
    bool operator==(const const_iterator &rhs) const {
      return container == rhs.container &&
             block == rhs.block &&
             index == rhs.index;
    }
    /**
     * some other operator for iterators.
     */
    bool operator!=(const iterator &rhs) const {
      return !(*this == rhs);
    }
    bool operator!=(const const_iterator &rhs) const {
      return !(*this == rhs);
    }
  };

  class const_iterator {
    /**
     * it should has similar member method as iterator.
     * you can copy them, but with care!
     * and it should be able to be constructed from an iterator.
     */
    private:
    Block* block;
    size_t index;
    const deque* container;

  public:
    /* ---------- 构造 ---------- */

    const_iterator() : block(nullptr), index(0), container(nullptr) {}

    const_iterator(Block* b, size_t i, const deque* c)
        : block(b), index(i), container(c) {}

    const_iterator(const iterator &other)
        : block(other.block), index(other.index),
          container(other.container) {}

    /* ---------- + - ---------- */

    const_iterator operator+(const int &n) const {
      if (!container)
        throw container_is_empty();
      const_iterator it = *this;
      return it += n;
    }

    const_iterator operator-(const int &n) const {
      if (!container)
        throw container_is_empty();
      const_iterator it = *this;
      return it -= n;
    }

    int operator-(const const_iterator &rhs) const {
      if (container != rhs.container)
        throw invalid_iterator();
      if (*this == rhs) return 0;

      int dist = 0;
      const_iterator tmp = rhs;

      if (tmp.block == block)
        return static_cast<int>(index) -
              static_cast<int>(tmp.index);

      /* 向后扫描 */
      while (tmp.block != container->tail) {
        if (tmp.block == block)
          return dist + static_cast<int>(index) -
                static_cast<int>(tmp.index);

        dist += tmp.block->size - tmp.index;
        tmp.block = tmp.block->next;
        tmp.index = 0;
      }

      /* 向前扫描 */
      dist = 0;
      tmp = rhs;
      while (tmp.block != container->head) {
        tmp.block = tmp.block->prev;
        if (tmp.block == block)
          return dist - static_cast<int>(tmp.block->size - index);

        dist -= tmp.block->size;
      }

      throw invalid_iterator();
    }

    const_iterator &operator+=(const int &n) {
      if (!container)
        throw container_is_empty();

      if (n >= 0) {
        int remain = n;
        while (remain > 0) {
          if (block == container->tail)
            throw invalid_iterator();

          size_t rest = block->size - index;
          if (remain < static_cast<int>(rest)) {
            index += remain;
            return *this;
          }
          remain -= rest;
          block = block->next;
          index = 0;
        }
      } else {
        int remain = -n;
        while (remain > 0) {
          if (block == container->head)
            throw invalid_iterator();

          if (remain <= static_cast<int>(index)) {
            index -= remain;
            return *this;
          }
          remain -= index;
          block = block->prev;
          index = block->size;
        }
      }
      return *this;
    }

    const_iterator &operator-=(const int &n) {
      return *this += (-n);
    }

    /* ---------- ++ ---------- */

    const_iterator operator++(int) {
      const_iterator tmp = *this;
      ++(*this);
      return tmp;
    }

    const_iterator &operator++() {
      if (!container)
        throw container_is_empty();
      if (block == container->tail)
        throw invalid_iterator();

      ++index;
      if (index == block->size) {
        block = block->next;
        index = 0;
      }
      return *this;
    }

    /* ---------- -- ---------- */

    const_iterator operator--(int) {
      const_iterator tmp = *this;
      --(*this);
      return tmp;
    }

    const_iterator &operator--() {
      if (!container)
        throw container_is_empty();

      if (block == container->tail) {
        block = container->tail->prev;
        index = block->size - 1;
        return *this;
      }

      if (index > 0) {
        --index;
      } else {
        block = block->prev;
        if (block == container->head)
          throw invalid_iterator();
        index = block->size - 1;
      }
      return *this;
    }

    /* ---------- 访问 ---------- */

    const T &operator*() const {
      if (!container || block == container->tail)
        throw invalid_iterator();
      return block->get(index);
    }

    const T *operator->() const noexcept {
      return &(block->get(index));
    }

    /* ---------- 比较 ---------- */

    bool operator==(const const_iterator &rhs) const {
      return container == rhs.container &&
            block == rhs.block &&
            index == rhs.index;
    }

    bool operator==(const iterator &rhs) const {
      return container == rhs.container &&
            block == rhs.block &&
            index == rhs.index;
    }

    bool operator!=(const const_iterator &rhs) const {
      return !(*this == rhs);
    }

    bool operator!=(const iterator &rhs) const {
      return !(*this == rhs);
    }
  };

  /**
   * constructors.
   */
  deque() : total_size(0) {
    head = new Block();
    tail = new Block();
    head->next = tail;
    tail->prev = head;
    fit_size = 8;
  }
  deque(const deque &other) {
    head = new Block();
    tail = new Block();
    head->next = tail;
    tail->prev = head;
  }

  /**
   * deconstructor.
   */
  ~deque() {
    clear();
    delete head;
    delete tail;
  }

  /**
   * assignment operator.
   */
  deque &operator=(const deque &other) {}

  /**
   * access a specified element with bound checking.
   * throw index_out_of_bound if out of bound.
   */
  T &at(const size_t &pos) {}
  const T &at(const size_t &pos) const {}
  T &operator[](const size_t &pos) {}
  const T &operator[](const size_t &pos) const {}

  /**
   * access the first element.
   * throw container_is_empty when the container is empty.
   */
  const T &front() const {}
  /**
   * access the last element.
   * throw container_is_empty when the container is empty.
   */
  const T &back() const {}

  /**
   * return an iterator to the beginning.
   */
  iterator begin() {}
  const_iterator cbegin() const {}

  /**
   * return an iterator to the end.
   */
  iterator end() {}
  const_iterator cend() const {}

  /**
   * check whether the container is empty.
   */
  bool empty() const {}

  /**
   * return the number of elements.
   */
  size_t size() const {}

  /**
   * clear all contents.
   */
  void clear() {
    Block *cur = head->next;
    while (cur != tail) {
      Block *tmp = cur->next;
      delete cur;
      cur = tmp;
    }
    head->next = tail;
    tail->prev = head;
    total_size = 0;
  }

  /**
   * insert value before pos.
   * return an iterator pointing to the inserted value.
   * throw if the iterator is invalid or it points to a wrong place.
   */
  iterator insert(iterator pos, const T &value) {}

  /**
   * remove the element at pos.
   * return an iterator pointing to the following element. if pos points to
   * the last element, return end(). throw if the container is empty,
   * the iterator is invalid, or it points to a wrong place.
   */
  iterator erase(iterator pos) {}

  /**
   * add an element to the end.
   */
  void push_back(const T &value) {}

  /**
   * remove the last element.
   * throw when the container is empty.
   */
  void pop_back() {}

  /**
   * insert an element to the beginning.
   */
  void push_front(const T &value) {}

  /**
   * remove the first element.
   * throw when the container is empty.
   */
  void pop_front() {}
};

} // namespace sjtu

#endif
