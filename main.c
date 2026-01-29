#include <stddef.h>
#include <stdio.h>
#include <unistd.h>

#define align4(x) (((((x) - 1) >> 2) << 2) + 4)

typedef struct s_block *t_block;
struct s_block {
  size_t size;
  t_block next;
  t_block prev;
  int free;
  void *ptr; // ptr = b->data
  char data[1];
};
#define BLOCK_SIZE (sizeof(struct s_block) - sizeof(char))

void *base = NULL;

t_block find_block(t_block *last, size_t size) {
  t_block b = base;
  while (b && !(b->free && b->size >= size)) {
    *last = b;
    b = b->next;
  };
  return b;
}

t_block get_block(void *p) { return (t_block)((char *)p - BLOCK_SIZE); }

int valid_addr(void *p) {
  if (base) {
    if (p > base && p < sbrk(0)) {
      return (p == get_block(p)->ptr);
    }
  }
  return 0;
}

void split_block(t_block b, size_t s) {
  t_block new = (t_block)(b->data + s);
  new->size = b->size - BLOCK_SIZE - s;
  new->next = b->next;
  new->prev = b;
  new->free = 1;
  b->size = s;
  b->next = new;
  if (new->next)
    new->next->prev = new;
}

t_block extend_heap(t_block last, size_t s) {
  t_block b;
  b = sbrk(0);
  if (sbrk(BLOCK_SIZE + s) == (void *)-1) {
    return NULL;
  }
  b->next = NULL;
  b->size = s;
  if (last) {
    last->next = b;
  }
  b->free = 0;
  b->ptr = b->data;
  b->prev = last;
  return b;
}

t_block fusion(t_block b) {
  if (b->next && b->next->free) {
    b->size += BLOCK_SIZE + b->next->size;
    b->next = b->next->next;
    if (b->next) {
      b->next->prev = b;
    }
  }
  return b;
}
void free(void *p) {
  t_block b;
  if (valid_addr(p)) {
    b = get_block(p);
    b->free = 1;
    if (b->prev && b->prev->free) {
      b = fusion(b->prev);
    }
    if (b->next) {
      fusion(b);
    } else {
      if (b->prev) {
        b->prev->next = NULL;
      } else {
        base = NULL;
      }
      brk(b);
    }
  }
}

void *malloc(size_t size) {
  t_block b, last;
  size_t s;
  s = align4(size);
  if (base) {
    last = base;
    b = find_block(&last, s);
    if (b) {
      if ((b->size - s) >= (BLOCK_SIZE + 4)) {
        split_block(b, s);
        b->free = 0;
      }
    } else {
      b = extend_heap(last, s);
      if (!b) {
        return NULL;
      }
    }
  } else {
    b = extend_heap(NULL, s);
    if (!b) {
      return NULL;
    }
    base = b;
  }
  return b->data;
}

void *calloc(size_t number, size_t s) {
  size_t *new;
  size_t total, i;
  new = malloc(number * s);
  if (new) {
    total = align4(number * s) << 2;
    for (i = 0; i < total; i++) {
      new[i] = 0;
    }
  }
  return new;
}

int main() {
  // int *p = malloc(sizeof(int));
  // *p = 5;
  // printf("%d\n", *p);
  // free(p);
  int *p = calloc(1, sizeof(int));
  printf("%d\n", *p);
  return 0;
}
