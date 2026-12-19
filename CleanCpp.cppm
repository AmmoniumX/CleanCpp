/* CleanCpp - Set of short yet useful C++ helpers to make writing C++ fun */
module;
#include "include/beman/cstring_view.hpp"

#include <cstdint>
#include <stdfloat>
// Feature-test macros are not exported by import std.
#include <version>

export module CleanCpp;

import std;

export namespace clean {

// Convenience type aliases and namespaces, meant to `using namespace
// clean::namespaces`
namespace namespaces {

// clang-format off

// "Basic" type aliases, assumed to be present
using std::size_t, std::ptrdiff_t;
using std::int8_t, std::int16_t, std::int32_t, std::int64_t;
using std::uint8_t, std::uint16_t, std::uint32_t, std::uint64_t;

// Conditional type aliases, must check
#if defined(INT128_MIN)
using std::int128_t;
#endif
#if defined(UINT128_MIN)
using std::uint128_t;
#endif

#if __STDCPP_FLOAT16_T__ == 1
using std::float16_t;
#endif
#if __STDCPP_FLOAT32_T__ == 1
using std::float32_t;
#endif
#if __STDCPP_FLOAT64_T__ == 1
using std::float64_t;
#endif
#if __STDCPP_FLOAT128_T__ == 1
using std::float128_t;
#endif
// clang-format on

namespace filesystem = std::filesystem;
namespace chrono = std::chrono;
namespace ranges = std::ranges;
namespace views = std::views;
} // namespace namespaces

using namespace namespaces;

using beman::cstring_view::cstring_view;

namespace detail {
template <typename T> struct array_size_impl;

template <typename T, size_t N>
struct array_size_impl<std::array<T, N>> : std::integral_constant<size_t, N> {};

template <typename T, template <typename...> class C>
struct instantiation_of_impl : std::false_type {};

template <template <typename...> class C, typename... Args>
struct instantiation_of_impl<C<Args...>, C> : std::true_type {};

template <typename T> struct is_optional : std::false_type {};
template <typename T> struct is_optional<std::optional<T>> : std::true_type {};

// Lightweight string_view alternative with std::optional semantics
struct OptionalCStringView {
  using value_type = cstring_view;

  const char *data = nullptr;

  constexpr OptionalCStringView() noexcept = default;

  constexpr OptionalCStringView(std::nullopt_t) noexcept
      : OptionalCStringView(nullptr) {}

  // nullptr denotes the empty optional. A non-null pointer must genuinely
  // be null-terminated: that is verified by routing it through
  // cstring_view's own constructor, the same check every other C string
  // handed to a cstring_view goes through.
  constexpr OptionalCStringView(const char *str)
      : data(str ? value_type(str).data() : nullptr) {}

  // Already validated by virtue of being a cstring_view.
  constexpr OptionalCStringView(value_type v) noexcept : data(v.data()) {}

  // Transform to std::optional equivalent
  [[nodiscard]] constexpr operator std::optional<std::string_view>() const {
    if (has_value()) {
      return std::make_optional<std::string_view>(data);
    } else {
      return std::nullopt;
    }
  }

  // Value checking
  [[nodiscard]] constexpr bool has_value() const noexcept {
    return data != nullptr;
  }

  [[nodiscard]] constexpr explicit operator bool() const noexcept {
    return has_value();
  }

  // Value accessing (throw on empty)
  [[nodiscard]] constexpr value_type value() const {
    if (!has_value()) {
      throw std::bad_optional_access();
    }
    return value_type(data);
  }

  [[nodiscard]] constexpr std::string string() const {
    if (!has_value()) {
      throw std::bad_optional_access();
    }
    return std::string(data);
  }

  [[nodiscard]] constexpr explicit operator value_type() const {
    return value();
  }

  [[nodiscard]] constexpr explicit operator std::string() const {
    return string();
  }

  [[nodiscard]] constexpr value_type operator*() const { return value(); }

  // Value accessing (with fallback). The fallback must itself be a
  // cstring_view so the null-termination guarantee holds regardless of
  // which branch is taken.
  [[nodiscard]] constexpr value_type
  value_or(value_type fallback) const noexcept {
    return data ? value_type(data) : fallback;
  }

  [[nodiscard]] constexpr std::string string_or(std::string fallback) const {
    return data ? std::string(data) : std::move(fallback);
  }

  // Monadic operations. f is invoked with a value_type (cstring_view), not a
  // std::string_view, so the null-termination guarantee carries into f.
  template <typename F> [[nodiscard]] constexpr auto and_then(F &&f) const {
    using U = std::remove_cvref_t<std::invoke_result_t<F, value_type>>;
    static_assert(detail::is_optional<U>::value,
                  "and_then: f must return an optional-like type");
    if (has_value()) {
      return U(std::invoke(std::forward<F>(f), value()));
    }
    return U{};
  }

  template <typename F> [[nodiscard]] constexpr auto transform(F &&f) const {
    using U = std::remove_cv_t<std::invoke_result_t<F, value_type>>;

    static_assert(std::is_object_v<U> && !std::is_array_v<U>,
                  "transform: f must return a non-array object type (not void "
                  "or a reference)");
    static_assert(!std::is_same_v<U, std::in_place_t> &&
                      !std::is_same_v<U, std::nullopt_t>,
                  "transform: f must not return in_place_t or nullopt_t");

    if (has_value())
      return std::optional<U>(std::in_place,
                              std::invoke(std::forward<F>(f), value()));
    return std::optional<U>{};
  }

  template <typename F>
  [[nodiscard]] constexpr value_type or_else(F &&f) const {
    using U = std::remove_cvref_t<std::invoke_result_t<F>>;
    static_assert(std::same_as<U, value_type>,
                  "or_else: f must return a cstring_view");

    if (has_value()) {
      return value();
    } else {
      return std::invoke(std::forward<F>(f));
    }
  }

  template <typename F>
  [[nodiscard]] constexpr std::string string_or_else(F &&f) const {
    using U = std::remove_cvref_t<std::invoke_result_t<F>>;
    static_assert(std::same_as<U, std::string>,
                  "or_else: f must return a string");

    if (has_value()) {
      return string();
    } else {
      return std::invoke(std::forward<F>(f));
    }
  }
};

template <> struct is_optional<OptionalCStringView> : std::true_type {};

// optional<T&>, implementation by Steve Downey
template <class T> class optional_ref {
public:
  using value_type = T &;

private:
  T *value_; // exposition only

public:
  //  \rSec3[optional.ctor]{Constructors}

  constexpr optional_ref() noexcept : value_(nullptr) {}

  constexpr optional_ref(std::nullopt_t) noexcept : value_(nullptr) {}

  constexpr optional_ref(const optional_ref &rhs) noexcept = default;
  constexpr optional_ref(optional_ref &&rhs) noexcept = default;

  template <class U = T>
    requires(!detail::is_optional<std::decay_t<U>>::value)
  constexpr explicit(!std::is_convertible_v<U, T>) optional_ref(U &&u) noexcept
      : value_(std::addressof(u)) {
    static_assert(std::is_constructible_v<std::add_lvalue_reference_t<T>, U>,
                  "Must be able to bind U to T&");
    static_assert(std::is_lvalue_reference<U>::value, "U must be an lvalue");
  }

  template <class U>
  constexpr explicit(!std::is_convertible_v<U, T>)
      optional_ref(const optional_ref<U> &rhs) noexcept
      : optional_ref(*rhs) {}

  //  \rSec3[optional.dtor]{Destructor}

  constexpr ~optional_ref() = default;

  // \rSec3[optional.assign]{Assignment}

  constexpr optional_ref &operator=(std::nullopt_t) noexcept {
    value_ = nullptr;
    return *this;
  }

  constexpr optional_ref &operator=(const optional_ref &rhs) noexcept = default;
  constexpr optional_ref &operator=(optional_ref &&rhs) noexcept = default;

  template <class U = T>
    requires(!is_optional<std::decay_t<U>>::value)
  constexpr optional_ref &operator=(U &&u) {
    static_assert(std::is_constructible_v<std::add_lvalue_reference_t<T>, U>,
                  "Must be able to bind U to T&");
    static_assert(std::is_lvalue_reference<U>::value, "U must be an lvalue");
    value_ = std::addressof(u);
    return *this;
  }

  template <class U>
  constexpr optional_ref &operator=(const optional_ref<U> &rhs) noexcept {
    static_assert(std::is_constructible_v<std::add_lvalue_reference_t<T>, U>,
                  "Must be able to bind U to T&");
    value_ = std::addressof(rhs.value());
    return *this;
  }

  template <class U>
    requires(!detail::is_optional<std::decay_t<U>>::value)
  constexpr optional_ref &emplace(U &&u) noexcept {
    return *this = std::forward<U>(u);
  }

  //   \rSec3[optional.swap]{Swap}

  constexpr void swap(optional_ref &rhs) noexcept {
    std::swap(value_, rhs.value_);
  }

  // \rSec3[optional.observe]{Observers}
  constexpr T *operator->() const noexcept { return value_; }

  constexpr T &operator*() const noexcept { return *value_; }

  constexpr explicit operator bool() const noexcept {
    return value_ != nullptr;
  }
  constexpr bool has_value() const noexcept { return value_ != nullptr; }

  constexpr T &value() const {
    if (has_value())
      return *value_;
    throw std::bad_optional_access();
  }

  template <class U> constexpr T value_or(U &&u) const {
    static_assert(
        std::is_constructible_v<std::add_lvalue_reference_t<T>, decltype(u)>,
        "Must be able to bind u to T&");
    return has_value() ? *value_ : std::forward<U>(u);
  }

  //   \rSec3[optional.monadic]{Monadic operations}

  template <class F> constexpr auto and_then(F &&f) const {
    using U = std::invoke_result_t<F, T &>;
    static_assert(detail::is_optional<U>::value, "F must return an optional");
    return (has_value()) ? std::invoke(std::forward<F>(f), *value_)
                         : std::remove_cvref_t<U>();
  }

  template <class F>
  constexpr auto transform(F &&f) const
      -> optional_ref<std::invoke_result_t<F, T &>> {
    using U = std::invoke_result_t<F, T &>;
    return (has_value())
               ? optional_ref<U>{std::invoke(std::forward<F>(f), *value_)}
               : optional_ref<U>{};
  }

  template <class F> constexpr optional_ref or_else(F &&f) const {
    using U = std::invoke_result_t<F>;
    static_assert(std::is_same_v<std::remove_cvref_t<U>, optional_ref>);
    return has_value() ? *value_ : std::forward<F>(f)();
  }

  constexpr void reset() noexcept { value_ = nullptr; }
  using iterator = T *;
  using const_iterator = const T *;

  // [optional.iterators], iterator support
  constexpr T *begin() noexcept {
    if (has_value()) {
      return value_;
    } else {
      return nullptr;
    }
  }
  constexpr const T *begin() const noexcept {
    if (has_value()) {
      return value_;
    } else {
      return nullptr;
    }
  }
  constexpr T *end() noexcept { return begin() + has_value(); }

  constexpr const T *end() const noexcept { return begin() + has_value(); }

  constexpr std::reverse_iterator<T *> rbegin() noexcept {
    return reverse_iterator(end());
  }
  constexpr std::reverse_iterator<const T *> rbegin() const noexcept {
    return reverse_iterator(end());
  }
  constexpr std::reverse_iterator<T *> rend() noexcept {
    return reverse_iterator(begin());
  }
  constexpr std::reverse_iterator<const T *> rend() const noexcept {
    return reverse_iterator(begin());
  }

  constexpr const T *cbegin() const noexcept { return begin(); }
  constexpr const T *cend() const noexcept { return end(); }
  constexpr std::reverse_iterator<const T *> crbegin() const noexcept {
    return rbegin();
  }
  constexpr std::reverse_iterator<const T *> crend() const noexcept {
    return rend();
  }
};

template <typename T> struct is_optional<optional_ref<T>> : std::true_type {};

// True when the optional refers to an object it does not own: optional_ref<T>,
// and std::optional<T&> on standard libraries that support it (C++26).
template <typename T> struct optional_holds_reference : std::false_type {};
template <typename T>
struct optional_holds_reference<std::optional<T>> : std::is_reference<T> {};
template <typename T>
struct optional_holds_reference<optional_ref<T>> : std::true_type {};

template <typename T> struct optional_chooser {
  using type = std::optional<T>;
};

template <> struct optional_chooser<cstring_view> {
  using type = OptionalCStringView;
};

// std::optional<T&> where the standard library provides it (C++26),
// optional_ref<T> otherwise.
template <typename T> struct optional_chooser<T &> {
#if __cpp_lib_optional >= 202506L
  using type = std::optional<T &>;
#else
  using type = optional_ref<T>;
#endif
};

} // namespace detail

// Optional template class with lightweight specializations and optional<T&>
template <typename T> using optional = detail::optional_chooser<T>::type;

template <typename T> auto make_optional(T val) -> optional<T> {
  return optional<T>(std::move(val));
}

// std::getenv wrapper
optional<clean::cstring_view> get_env(const char *name) {
  if (const char *val = std::getenv(name); val) {
    return clean::cstring_view(val);
  }
  return std::nullopt;
}

// common overloaded pattern for std::visit
template <class... Ts> struct overloaded : Ts... {
  using Ts::operator()...;
};

// from_chars using std::expected
template <typename Num>
std::expected<Num, std::errc> from_chars(std::string_view sv) {
  Num num;
  auto [ptr, ec]{std::from_chars(sv.data(), sv.data() + sv.size(), num)};
  if (ec == std::errc()) {
    return num;
  }
  return std::unexpected(ec);
}

// to_chars using std::expected
template <typename Num>
std::expected<std::string, std::errc> to_chars(Num num,
                                               const size_t buf_size = 30) {
  std::vector<char> buf(buf_size);
  auto [ptr, ec] = std::to_chars(buf.begin(), buf.begin() + buf_size, num);
  if (ec == std::errc()) {
    return std::string(buf.begin(), ptr - buf.begin());
  }
  return std::unexpected(ec);
}

// expected to optional conversion
template <typename T, typename Err>
clean::optional<T> into_optional(std::expected<T, Err> expected) {
  if (expected) {
    return clean::make_optional(expected.value());
  }
  return std::nullopt;
}

// Getting the size of an array should be array_size instead of tuple_size
template <typename T> using array_size = detail::array_size_impl<T>::value;

// Concept helpers
template <typename T, template <typename...> class C>
concept InstantiationOf = detail::instantiation_of_impl<T, C>::value;

template <typename T, typename... Args>
concept AnyOf = (... or std::is_same_v<T, Args>);

template <typename T>
concept AnyOptional = clean::detail::is_optional<T>::value;

// optional to expected conversion for every type optional_chooser yields.
template <AnyOptional Opt, typename Err> auto into_expected(Opt opt, Err err) {
  // *opt is a reference for std::optional<T> too, so whether to wrap is decided
  // by the optional's type. Wrapping an owning optional's value would dangle
  // once opt goes out of scope.
  using Value = std::remove_reference_t<decltype(*opt)>;
  using ValueRet =
      std::conditional_t<detail::optional_holds_reference<Opt>::value,
                         std::reference_wrapper<Value>, Value>;
  using Result = std::expected<ValueRet, Err>;

  if (opt) {
    return Result(*opt);
  }
  return Result(std::unexpect, err);
}

// Make a std::runtime_error with a formatted message
template <typename... Args>
std::runtime_error make_runtime_error(std::format_string<Args...> fmt,
                                      Args &&...args) {
  return std::runtime_error(std::format(fmt, std::forward<Args>(args)...));
}

} // namespace clean
