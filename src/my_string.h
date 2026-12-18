#ifndef MY_STRING_H_
#define MY_STRING_H_

#include <cstddef>
#include <ostream>

class String {
 public:
  static constexpr size_t npos = static_cast<size_t>(-1);

  String();
  String(const char* text);
  String(const String& other);
  String(String&& other) noexcept;
  String& operator=(const String& other);
  String& operator=(String&& other) noexcept;
  String& operator=(const char* text);
  ~String();

  const char* c_str() const;
  const char* data() const;
  size_t size() const;
  size_t length() const;
  bool empty() const;
  char& operator[](size_t index);
  const char& operator[](size_t index) const;
  char back() const;

  void clear();
  void push_back(char ch);
  void pop_back();
  String& append(const char* text);
  String& append(const String& other);
  String& append(char ch);

  String& operator+=(const String& other);
  String& operator+=(const char* text);
  String& operator+=(char ch);

  int compare(const String& other) const;
  int compare(const char* text) const;
  size_t find(char ch, size_t start = 0) const;
  bool starts_with(const char* prefix) const;
  String substr(size_t pos, size_t len = npos) const;
  String trim() const;

  friend String operator+(const String& a, const String& b);
  friend String operator+(const String& a, const char* b);
  friend String operator+(const char* a, const String& b);

  friend bool operator==(const String& a, const String& b);
  friend bool operator!=(const String& a, const String& b);
  friend bool operator<(const String& a, const String& b);
  friend bool operator>(const String& a, const String& b);
  friend bool operator<=(const String& a, const String& b);
  friend bool operator>=(const String& a, const String& b);

  friend std::ostream& operator<<(std::ostream& out, const String& text);

 private:
  char* data_ = nullptr;
  size_t size_ = 0;
  size_t capacity_ = 0;

  static size_t StrLength(const char* text);
  static int StrCompare(const char* a, size_t aLen, const char* b,
                        size_t bLen);
  void Assign(const char* text, size_t length);
  void ReserveFor(size_t requiredSize);
};

String IntToString(int value);

#endif  // MY_STRING_H_
