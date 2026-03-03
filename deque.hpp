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

  size_t calc_size() const {
    return static_cast<size_t>(std::sqrt(total_size + 1)) + 8;
  }

  void split_block(Block *block) {
    size_t half = (block->size + 1) >> 1;
    size_t new_cap = block->size - half;
    if (new_cap < fit_size) new_cap = fit_size;
    Block *new_block = new Block(new_cap);

    new_block->next = block->next;
    new_block->prev = block;
    block->next->prev = new_block;
    block->next = new_block;

    for (size_t i = half ; i < block->size ; i++) {
      new_block->push_back(block->get(i));
    }

    for (size_t i = half ; i< block->size ; i++) {
      (block->data + ((block->front + i) % block->capacity))->~T();
    }

    block->size = half;
  }

  void merge_block(Block* a, Block* b) {
    size_t total = a->size + b->size;
    if (a->capacity < total) {
        Block* new_block = new Block(total);
        for (size_t i = 0; i < a->size; ++i)
            new_block->push_back(a->get(i));
        for (size_t i = 0; i < b->size; ++i)
            new_block->push_back(b->get(i));

        new_block->prev = a->prev;
        new_block->next = b->next;
        a->prev->next = new_block;
        b->next->prev = new_block;

        delete a;
        delete b;
    } 
    else {
        for (size_t i = 0; i < b->size; ++i)
            a->push_back(b->get(i));
        a->next = b->next;
        b->next->prev = a;
        delete b;
    }
}

  void try_merge_around(Block* b) {
    if (!b || b == head || b == tail) return;
    
    //前块
    if (b->prev != head) {
      Block* prev_block = b->prev;
      if (prev_block->size + b->size < fit_size) {
        merge_block(prev_block, b);
        return;
      }
    }
    
    //后块
    if (b->next != tail) {
      Block* next_block = b->next;
      if (b->size + next_block->size < fit_size) {
        merge_block(b, next_block);
        return;
      }
    }
  }

public:
  class const_iterator;
  class iterator {
    friend class deque;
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
 
      size_t lhs_pos = 0;
      
      Block *cur = container->head;
      while (cur != block) {
          lhs_pos += cur->size;
          cur = cur->next;
      }
      lhs_pos += index;

      size_t rhs_pos = 0;
        
      cur = container->head;
      while (cur != rhs.block) {
          rhs_pos += cur->size;
          cur = cur->next;
      }
      rhs_pos += rhs.index;
      return static_cast<int>(lhs_pos) - static_cast<int>(rhs_pos);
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
      friend class deque;
    private:
    Block* block;
    size_t index;
    const deque* container;

  public:
    const_iterator() : block(nullptr), index(0), container(nullptr) {}
    const_iterator(Block* b, size_t i, const deque* c)
        : block(b), index(i), container(c) {}
    const_iterator(const iterator &other)
        : block(other.block), index(other.index),
          container(other.container) {}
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

      size_t lhs_pos = 0;
      
      Block *cur = container->head;
      while (cur != block) {
          lhs_pos += cur->size;
          cur = cur->next;
      }
      lhs_pos += index;

      size_t rhs_pos = 0;
        
      cur = container->head;
      while (cur != rhs.block) {
          rhs_pos += cur->size;
          cur = cur->next;
      }
      rhs_pos += rhs.index;
      return static_cast<int>(lhs_pos) - static_cast<int>(rhs_pos);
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

    const T &operator*() const {
      if (!container || block == container->tail)
        throw invalid_iterator();
      return block->get(index);
    }

    const T *operator->() const noexcept {
      return &(block->get(index));
    }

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
    total_size = 0;
    fit_size = other.fit_size;

    Block* cur = other.head->next;
    while (cur != other.tail) {
      Block* nb = new Block(cur->capacity);
      for (size_t i = 0; i < cur->size; i++) {
        nb->push_back(cur->get(i));
      }

      nb->prev = tail->prev;
      nb->next = tail;
      tail->prev->next = nb;
      tail->prev = nb;

      total_size += cur->size;
      cur = cur->next;
    }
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
  deque &operator=(const deque &other) {
    if (this == &other) return *this;

    deque tmp(other);

    std::swap(head, tmp.head);
    std::swap(tail, tmp.tail);
    std::swap(total_size, tmp.total_size);
    std::swap(fit_size, tmp.fit_size);

    return *this;
  }

  /**
   * access a specified element with bound checking.
   * throw index_out_of_bound if out of bound.
   */
  T &at(const size_t &pos) {
    if (pos >= total_size)
      throw index_out_of_bound();

    size_t cur_index = pos;
    Block* cur = head->next;

    while (cur != tail) {
      if (cur_index < cur->size)
        return cur->get(cur_index);
      cur_index -= cur->size;
      cur = cur->next;
    }
    throw index_out_of_bound();
  }
  const T &at(const size_t &pos) const {
    if (pos >= total_size)
      throw index_out_of_bound();

    size_t cur_index = pos;
    Block* cur = head->next;

    while (cur != tail) {
      if (cur_index < cur->size)
        return cur->get(cur_index);
      cur_index -= cur->size;
      cur = cur->next;
    }
    throw index_out_of_bound();
  }
  T &operator[](const size_t &pos) {
    size_t cur_index = pos;
    Block* cur = head->next;

    while (cur != tail) {
      if (cur_index < cur->size)
        return cur->get(cur_index);
      cur_index -= cur->size;
      cur = cur->next;
    }
    throw index_out_of_bound();
  }
  const T &operator[](const size_t &pos) const {
    size_t cur_index = pos;
    Block* cur = head->next;

    while (cur != tail) {
      if (cur_index < cur->size)
        return cur->get(cur_index);
      cur_index -= cur->size;
      cur = cur->next;
    }
    throw index_out_of_bound();
  }

  /**
   * access the first element.
   * throw container_is_empty when the container is empty.
   */
  const T &front() const {
    if (total_size == 0)
      throw container_is_empty();
    return head->next->get(0);
  }
  /**
   * access the last element.
   * throw container_is_empty when the container is empty.
   */
  const T &back() const {
    if (total_size == 0)
      throw container_is_empty();
    Block* last = tail->prev;
    return last->get(last->size - 1);
  }

  /**
   * return an iterator to the beginning.
   */
  iterator begin() {
    if (head->next == tail)
      return end();
    return iterator(head->next, 0, this);
  }
  const_iterator cbegin() const {
    if (head->next == tail)
      return cend();
    return const_iterator(head->next, 0, this);
  }

  /**
   * return an iterator to the end.
   */
  iterator end() {
    return iterator(tail, 0, this);
  }
  const_iterator cend() const {
    return const_iterator(tail, 0, this);
  }

  /**
   * check whether the container is empty.
   */
  bool empty() const {
    return total_size == 0;
  }

  /**
   * return the number of elements.
   */
  size_t size() const {
    return total_size;
  }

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
    fit_size = 8;
  }

  /**
   * insert value before pos.
   * return an iterator pointing to the inserted value.
   * throw if the iterator is invalid or it points to a wrong place.
   */
  iterator insert(iterator pos, const T &value) {
    /*
    1.检查 iterator 合法
    2.若 pos == end() → push_back
    3.在块内移动元素腾位置
    4.构造
    5.total_size++
    */
    if (pos.container != this)
      throw invalid_iterator();

    if (pos.block == tail) {
      push_back(value);
      return iterator(tail->prev, tail->prev->size - 1, this);
    }

    Block* b = pos.block;
    size_t idx = pos.index;

    if (b->size == b->capacity) {
        size_t half = (b->size + 1) >> 1;
        split_block(b);

        if (idx >= half) {
            b = b->next;
            idx -= half;
        }

        pos.block = b;
        pos.index = idx;
    }

    for (size_t i = b->size; i > idx; i--) {
      size_t from = (b->front + i - 1) % b->capacity;
      size_t to   = (b->front + i) % b->capacity;
      new (b->data + to) T(b->data[from]);
      (b->data + from)->~T();
    }

    size_t real = (b->front + idx) % b->capacity;
    new (b->data + real) T(value);

    ++b->size;
    ++total_size;

    // maintain();
    return iterator(b, idx, this);
  }

  /**
   * remove the element at pos.
   * return an iterator pointing to the following element. if pos points to
   * the last element, return end(). throw if the container is empty,
   * the iterator is invalid, or it points to a wrong place.
   */
  
  iterator erase(iterator pos) {
    if (total_size == 0)
        throw container_is_empty();
    if (pos.container != this || pos.block == tail)
        throw invalid_iterator();

    size_t global_idx = 0;
    Block* cur = head->next;
    while (cur != pos.block) {
        global_idx += cur->size;
        cur = cur->next;
    }
    global_idx += pos.index;

    Block* b = pos.block;
    size_t idx = pos.index;

    size_t real = (b->front + idx) % b->capacity;
    (b->data + real)->~T();

    for (size_t i = idx; i + 1 < b->size; ++i) {
        size_t from = (b->front + i + 1) % b->capacity;
        size_t to   = (b->front + i) % b->capacity;
        new (b->data + to) T(b->data[from]);
        (b->data + from)->~T();
    }

    --b->size;
    --total_size;

    if (b->size == 0) {
        b->prev->next = b->next;
        b->next->prev = b->prev;
        delete b;
        b = nullptr;
    }

    if (b && b->size < fit_size / 2)
        try_merge_around(b);

    if (global_idx == total_size)       
        return end();
    else {
        cur = head->next;
        size_t remaining = global_idx;
        while (cur != tail && remaining >= cur->size) {
            remaining -= cur->size;
            cur = cur->next;
        }
        return iterator(cur, remaining, this);
    }
  }

  /**
   * add an element to the end.
   */
  void push_back(const T &value) {
    if (tail->prev == head || tail->prev->size == tail->prev->capacity) {
      fit_size = calc_size();
      Block* nb = new Block(fit_size);
      nb->prev = tail->prev;
      nb->next = tail;
      tail->prev->next = nb;
      tail->prev = nb;
    }

    tail->prev->push_back(value);
    ++total_size;
  }

  /**
   * remove the last element.
   * throw when the container is empty.
   */
  void pop_back() {
    if (total_size == 0)
      throw container_is_empty();

    Block* last = tail->prev;
    last->pop_back();
    --total_size;

    if (last->size == 0) {
      last->prev->next = tail;
      tail->prev = last->prev;
      delete last;
    }
  }

  /**
   * insert an element to the beginning.
   */
  void push_front(const T &value) {
    if (head->next == tail || head->next->size == head->next->capacity) {
      fit_size = calc_size();
      Block* nb = new Block(fit_size);
      nb->next = head->next;
      nb->prev = head;
      head->next->prev = nb;
      head->next = nb;
    }

    head->next->push_front(value);
    ++total_size;
  }

  /**
   * remove the first element.
   * throw when the container is empty.
   */
  void pop_front() {
    if (total_size == 0)
      throw container_is_empty();

    Block* first = head->next;
    first->pop_front();
    --total_size;

    if (first->size == 0) {
      head->next = first->next;
      first->next->prev = head;
      delete first;
    }
  }
};

} // namespace sjtu

#endif