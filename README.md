# Clean C++

A set of nice C++ utilities and libraries that promote clean and efficient coding practices. All in one module file.

## Features

- `using namespace clean::namespaces`: Convenient `using` statements for fixed-width integer types (`int8_t`, `uint8_t`, etc.), as well as for some `std::` namespaces ( `chrono`, `filesystem`, `ranges`, `views`). Add this single `using namespace` statement and gain access to all of them.

- `clean::cstring_view`: `std::string_view` specialization with null-termination guarantee

  - Uses `beman::cstring_view` for the implementation, which is a required include

- `clean::optional<T>`: Optional type with specializations for `T&` and `clean::cstring_view`. Works in both C++23 and C++26, using `std::optional<T&>` directly in C++26, and a custom implementation in C++23.

- `clean::get_env`: Wrapper for `std::getenv` that returns `clean::optional<clean::cstring_view>`

- `clean::overloaded<Ts...>`: Helper for creating overloaded function objects from multiple lambdas. Common pattern for `std::visit`.

- `clean::from_chars(std::string_view)`: Wrapper for `std::from_chars` that returns `std::expected<Num, std::errc>`

- `clean::to_chars(Num, size_t buffer_size = 30)`: Wrapper for `std::to_chars` that returns `std::expected<std::string, std::errc>`. Uses the specified buffer size.

- `clean::into_optional(std::expected<T, Err>)`: Converts `std::expected<T, Err>` into `clean::optional<T>`. Returns `clean::nullopt` if the expected is an error.

- `clean::into_expected(clean::optional<T>, Err)`: Converts `clean::optional<T>` into `std::expected<T, Err>`.

- `clean::InstantiationOf<T, Template>`: Checks if `T` is an instantiation of the template `Template`.

- `clean::AnyOf<T, Ts...>`: Checks if `T` is any of the types in `Ts...`.

- `clean::array_size<std::array<T, N>>`: Returns the size of a `std::array`. Callable in place of `sstd::tuple_size` for `std::array`.

- `clean::make_runtime_error(std::format_stinrg, Args...)`: Creates a `std::runtime_error` with a formatted message.

## Planned Features

- `clean::expected<T, Err>`: Expected type with specializations for `T&` and `clean::cstring_view`. 

- Some way to easily specify specializations for `clean::expected<T, Err>` and `clean::optional<T>` without too much boilerplate/duplicated code. Possibly via macros.
