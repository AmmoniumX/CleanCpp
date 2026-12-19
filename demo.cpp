#include <cassert>
#include <stdlib.h>
#include <version>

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
  setenv("CLEANCPP_TEST_VAR", "42", 0);
  auto present = clean::get_env("CLEANCPP_TEST_VAR");
  assert(present);

  auto chained = clean::into_expected(present, std::errc::invalid_argument)
                     .and_then([](clean::cstring_view v) {
                       return clean::from_chars<int>(v);
                     });
  assert(chained.has_value());
  assert(*chained == 42);

  auto int_expected = clean::into_expected(clean::optional<int>{5},
                                           std::errc::invalid_argument);
  assert(int_expected.has_value() && *int_expected == 5);

#if __cpp_lib_optional >= 202506L
  int std_target = 1;
  auto std_ref_expected = clean::into_expected(std::optional<int &>(std_target),
                                               std::errc::invalid_argument);
  assert(std_ref_expected.has_value());
  std_ref_expected->get() = 2;
  assert(std_target == 2);
#endif

  int target = 7;
  clean::optional<int &> ref_opt = target;
  auto ref_expected = clean::into_expected(ref_opt, std::errc::invalid_argument);
  assert(ref_expected.has_value());
  ref_expected->get() = 8;
  assert(target == 8);

  clean::optional<const int &> const_ref(ref_opt);
  assert(const_ref.has_value() && &*const_ref == &target);

  auto empty_ref =
      clean::into_expected(clean::optional<int &>{}, std::errc::invalid_argument);
  assert(!empty_ref.has_value());
  assert(empty_ref.error() == std::errc::invalid_argument);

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
