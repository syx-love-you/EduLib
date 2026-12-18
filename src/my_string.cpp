#include "my_string.h"

#include <cctype>

size_t String::StrLength(const char* text) {
  if (!text) {
    return 0;
  }
  size_t length = 0;
  while (text[length] != '\0') {
    ++length;
  }
  return length;
}

int String::StrCompare(const char* a, size_t aLen, const char* b,
                       size_t bLen) {
  size_t common = aLen < bLen ? aLen : bLen;
  for (size_t i = 0; i < common; ++i) {
    unsigned char ca = static_cast<unsigned char>(a[i]);
    unsigned char cb = static_cast<unsigned char>(b[i]);
    if (ca < cb) {
      return -1;
    }
    if (ca > cb) {
      return 1;
    }
  }
  if (aLen < bLen) {
    return -1;
  }
  if (aLen > bLen) {
    return 1;
  }
  return 0;
}

void String::ReserveFor(size_t requiredSize) {
  size_t needed = requiredSize + 1;
  if (needed <= capacity_) {
    return;
  }
  size_t newCapacity = capacity_ == 0 ? 16 : capacity_;
  while (newCapacity < needed) {
    newCapacity *= 2;
  }
  char* newData = new char[newCapacity];
  for (size_t i = 0; i < size_; ++i) {
    newData[i] = data_[i];
  }
  newData[size_] = '\0';
  delete[] data_;
  data_ = newData;
  capacity_ = newCapacity;
}

void String::Assign(const char* text, size_t length) {
  ReserveFor(length);
  for (size_t i = 0; i < length; ++i) {
    data_[i] = text ? text[i] : '\0';
  }
  data_[length] = '\0';
  size_ = length;
}

String::String() = default;

String::String(const char* text) {
  size_t length = StrLength(text);
  Assign(text, length);
}

String::String(const String& other) {
  Assign(other.c_str(), other.size_);
}

String::String(String&& other) noexcept
    : data_(other.data_), size_(other.size_), capacity_(other.capacity_) {
  other.data_ = nullptr;
  other.size_ = 0;
  other.capacity_ = 0;
}

String& String::operator=(const String& other) {
  if (this != &other) {
    Assign(other.c_str(), other.size_);
  }
  return *this;
}

String& String::operator=(String&& other) noexcept {
  if (this != &other) {
    delete[] data_;
    data_ = other.data_;
    size_ = other.size_;
    capacity_ = other.capacity_;
    other.data_ = nullptr;
    other.size_ = 0;
    other.capacity_ = 0;
  }
  return *this;
}

String& String::operator=(const char* text) {
  size_t length = StrLength(text);
  Assign(text, length);
  return *this;
}

String::~String() { delete[] data_; }

const char* String::c_str() const { return data_ ? data_ : ""; }

const char* String::data() const { return c_str(); }

size_t String::size() const { return size_; }

size_t String::length() const { return size_; }

bool String::empty() const { return size_ == 0; }

char& String::operator[](size_t index) { return data_[index]; }

const char& String::operator[](size_t index) const { return data_[index]; }

char String::back() const { return size_ > 0 ? data_[size_ - 1] : '\0'; }

void String::clear() {
  size_ = 0;
  if (data_) {
    data_[0] = '\0';
  }
}

void String::push_back(char ch) {
  ReserveFor(size_ + 1);
  data_[size_] = ch;
  size_++;
  data_[size_] = '\0';
}

void String::pop_back() {
  if (size_ > 0) {
    size_--;
    if (data_) {
      data_[size_] = '\0';
    }
  }
}

String& String::append(const char* text) {
  if (!text) {
    return *this;
  }
  size_t length = StrLength(text);
  ReserveFor(size_ + length);
  for (size_t i = 0; i < length; ++i) {
    data_[size_ + i] = text[i];
  }
  size_ += length;
  data_[size_] = '\0';
  return *this;
}

String& String::append(const String& other) {
  if (this == &other) {
    String copy(other);
    return append(copy);
  }
  return append(other.c_str());
}

String& String::append(char ch) {
  push_back(ch);
  return *this;
}

String& String::operator+=(const String& other) { return append(other); }

String& String::operator+=(const char* text) { return append(text); }

String& String::operator+=(char ch) { return append(ch); }

int String::compare(const String& other) const {
  return StrCompare(c_str(), size_, other.c_str(), other.size_);
}

int String::compare(const char* text) const {
  return StrCompare(c_str(), size_, text ? text : "", StrLength(text));
}

size_t String::find(char ch, size_t start) const {
  if (start >= size_) {
    return npos;
  }
  for (size_t i = start; i < size_; ++i) {
    if (data_[i] == ch) {
      return i;
    }
  }
  return npos;
}

bool String::starts_with(const char* prefix) const {
  if (!prefix) {
    return true;
  }
  size_t length = StrLength(prefix);
  if (length > size_) {
    return false;
  }
  for (size_t i = 0; i < length; ++i) {
    if (data_[i] != prefix[i]) {
      return false;
    }
  }
  return true;
}

String String::substr(size_t pos, size_t len) const {
  if (pos >= size_) {
    return String();
  }
  size_t available = size_ - pos;
  size_t take = (len == npos || len > available) ? available : len;
  String result;
  result.Assign(c_str() + pos, take);
  return result;
}

String String::trim() const {
  size_t begin = 0;
  while (begin < size_ &&
         std::isspace(static_cast<unsigned char>(data_[begin]))) {
    ++begin;
  }
  size_t end = size_;
  while (end > begin &&
         std::isspace(static_cast<unsigned char>(data_[end - 1]))) {
    --end;
  }
  return substr(begin, end - begin);
}

String operator+(const String& a, const String& b) {
  String result(a);
  result += b;
  return result;
}

String operator+(const String& a, const char* b) {
  String result(a);
  result += b;
  return result;
}

String operator+(const char* a, const String& b) {
  String result(a);
  result += b;
  return result;
}

bool operator==(const String& a, const String& b) {
  return a.compare(b) == 0;
}

bool operator!=(const String& a, const String& b) {
  return a.compare(b) != 0;
}

bool operator<(const String& a, const String& b) {
  return a.compare(b) < 0;
}

bool operator>(const String& a, const String& b) {
  return a.compare(b) > 0;
}

bool operator<=(const String& a, const String& b) {
  return a.compare(b) <= 0;
}

bool operator>=(const String& a, const String& b) {
  return a.compare(b) >= 0;
}

std::ostream& operator<<(std::ostream& out, const String& text) {
  out << text.c_str();
  return out;
}

String IntToString(int value) {
  char reversed[32];
  size_t length = 0;
  bool negative = value < 0;
  unsigned int magnitude = 0;
  if (negative) {
    magnitude = static_cast<unsigned int>(-(value + 1)) + 1U;
  } else {
    magnitude = static_cast<unsigned int>(value);
  }
  if (magnitude == 0) {
    reversed[length++] = '0';
  } else {
    while (magnitude > 0) {
      reversed[length++] = static_cast<char>('0' + (magnitude % 10U));
      magnitude /= 10U;
    }
  }
  if (negative) {
    reversed[length++] = '-';
  }
  char buffer[32];
  for (size_t i = 0; i < length; ++i) {
    buffer[i] = reversed[length - 1 - i];
  }
  buffer[length] = '\0';
  return String(buffer);
}
