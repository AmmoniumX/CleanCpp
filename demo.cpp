#include <cassert>
#include <stdlib.h>

import std;
import CleanCpp;

using namespace clean::namespaces;

template <typename T>
concept SomeString = clean::InstantiationOf<T, std::basic_string>;

template <typename T>
concept StandardString =
    clean::AnyOf<T, std::string, std::wstring, std::u8string, std::u16string,
                 std::u32string>;

struct my_char_traits : public std::char_traits<char> {
  static bool eq(char c1, char c2) {
    return std::toupper(static_cast<unsigned char>(c1)) ==
           std::toupper(static_cast<unsigned char>(c2));
  }
};
using non_standard_string =
    std::basic_string<char, my_char_traits, std::allocator<char>>;

int main() {
  setenv("CLEANCPP_TEST_VAR", "hello", 1);
  auto present = clean::get_env("CLEANCPP_TEST_VAR");
  assert(present);

  auto chained = present.and_then([](clean::cstring_view v) {
    return clean::optional<std::string_view>(v.c_str());
  });
  assert(chained.has_value());
  assert(*chained == "hello");

  static_assert(SomeString<std::string>, "should satisfy SomeString concept");
  static_assert(SomeString<non_standard_string>,
                "should satisfy SomeString concept");
  static_assert(!SomeString<int>, "should not satisfy SomeString concept");

  static_assert(StandardString<std::string>,
                "should satisfy StandardString concept");
  static_assert(!StandardString<non_standard_string>,
                "should not satisfy StandardString concept");

  int value = 42;
  clean::optional<int &> opt_ref = value;
  assert(opt_ref.has_value());
  *opt_ref = 100;
  assert(value == 100);

  clean::optional<int &> opt_ref_empty;
  assert(!opt_ref_empty.has_value());

  try {
    throw clean::make_runtime_error("This is a test error: {}", 42);
  } catch (const std::runtime_error &e) {
    assert(std::string_view(e.what()) == "This is a test error: 42");
  }

  std::println("All checks passed");
}
