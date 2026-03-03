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
      
      // 同一块内
      if (rhs.block == block) {
        return static_cast<int>(index) - static_cast<int>(rhs.index);
      }
      
      // 计算总距离：从 rhs 到 *this
      int dist = 0;
      
      // 从 rhs 开始向后找
      iterator tmp = rhs;
      while (tmp.block != container->tail) {
        if (tmp.block == block) {
          return dist + static_cast<int>(index) - static_cast<int>(tmp.index);
        }
        dist += tmp.block->size - tmp.index;
        tmp.block = tmp.block->next;
        tmp.index = 0;
      }
      
      // 如果向后没找到，说明 *this 在 rhs 前面，计算负数
      dist = 0;
      tmp = *this;
      while (tmp.block != container->tail) {
        if (tmp.block == rhs.block) {
          return -(dist + static_cast<int>(rhs.index) - static_cast<int>(tmp.index));
        }
        dist += tmp.block->size - tmp.index;
        tmp.block = tmp.block->next;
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
      friend class deque;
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

      // 同一块内
      if (rhs.block == block) {
        return static_cast<int>(index) - static_cast<int>(rhs.index);
      }

      // 从 rhs 开始向后找
      int dist = 0;
      const_iterator tmp = rhs;
      while (tmp.block != container->tail) {
        if (tmp.block == block) {
          return dist + static_cast<int>(index) - static_cast<int>(tmp.index);
        }
        dist += tmp.block->size - tmp.index;
        tmp.block = tmp.block->next;
        tmp.index = 0;
      }

      // 如果向后没找到，说明 *this 在 rhs 前面，计算负数
      dist = 0;
      tmp = *this;
      while (tmp.block != container->tail) {
        if (tmp.block == rhs.block) {
          return -(dist + static_cast<int>(rhs.index) - static_cast<int>(tmp.index));
        }
        dist += tmp.block->size - tmp.index;
        tmp.block = tmp.block->next;
        tmp.index = 0;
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
    total_size = 0;
    fit_size = other.fit_size;

    Block* cur = other.head->next;
    while (cur != other.tail) {
      Block* nb = new Block(cur->capacity);
      for (size_t i = 0; i < cur->size; ++i) {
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
    6.maintain() 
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

    // 块内右移
    for (size_t i = b->size; i > idx; --i) {
      size_t from = (b->front + i - 1) % b->capacity;
      size_t to   = (b->front + i) % b->capacity;
      new (b->data + to) T(b->data[from]);
      (b->data + from)->~T();
    }

    size_t real = (b->front + idx) % b->capacity;
    new (b->data + real) T(value);

    ++b->size;
    ++total_size;

    return iterator(b, idx, this);
  }

  /**
   * remove the element at pos.
   * return an iterator pointing to the following element. if pos points to
   * the last element, return end(). throw if the container is empty,
   * the iterator is invalid, or it points to a wrong place.
   */
  iterator erase(iterator pos) {
    /*
    1.检查合法
    2.记录返回位置
    3.析构当前元素
    4.块内左移
    5.total_size--
    6.若块空删除
    */
    if (total_size == 0)
      throw container_is_empty();
    if (pos.container != this || pos.block == tail)
      throw invalid_iterator();

    Block* b = pos.block;
    size_t idx = pos.index;

    size_t real = (b->front + idx) % b->capacity;
    (b->data + real)->~T();

    // 左移
    for (size_t i = idx; i + 1 < b->size; ++i) {
      size_t from = (b->front + i + 1) % b->capacity;
      size_t to   = (b->front + i) % b->capacity;
      new (b->data + to) T(b->data[from]);
      (b->data + from)->~T();
    }

    --b->size;
    --total_size;

    // 构造返回迭代器
    iterator ret;
    if (idx < b->size) {
      // 如果删除的不是块中最后一个元素，返回当前索引
      ret = iterator(b, idx, this);
    } else {
      // 否则返回下一个块
      if (b->size == 0) {
        // 如果当前块变空了，返回下一个块
        ret = iterator(b->next, 0, this);
      } else {
        // 否则返回当前块的下一个位置（已经不存在）
        ret = iterator(b->next, 0, this);
      }
    }

    if (b->size == 0) {
      b->prev->next = b->next;
      b->next->prev = b->prev;
      delete b;
    }

    return ret;
  }

  /**
   * add an element to the end.
   */
  void push_back(const T &value) {
    if (tail->prev == head || tail->prev->size == tail->prev->capacity) {
      fit_size = clac_size();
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
      fit_size = clac_size();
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
