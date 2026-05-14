#include <iostream>
#include <type_traits>
#include <cstddef>

namespace detail {

    template <std::size_t N, typename... Ts>
    struct at;

    template <typename T, typename... Ts>
    struct at<0, T, Ts...> { using type = T; };

    template <std::size_t N, typename T, typename... Ts>
    struct at<N, T, Ts...> {
        static_assert(N <= sizeof...(Ts), "TypeList: index out of range");
        using type = typename at<N - 1, Ts...>::type;
    };

    template <typename T, typename... Ts>
    struct contains : std::false_type {};

    template <typename T, typename U, typename... Ts>
    struct contains<T, U, Ts...>
        : std::conditional_t<std::is_same_v<T, U>,
                             std::true_type,
                             contains<T, Ts...>> {};

    template <typename T, typename... Ts>
    struct index_of;

    template <typename T, typename... Ts>
    struct index_of<T, T, Ts...> {
        static constexpr std::size_t value = 0;
    };

    template <typename T, typename U, typename... Ts>
    struct index_of<T, U, Ts...> {
        static constexpr std::size_t value = 1 + index_of<T, Ts...>::value;
    };

}

template <typename... Ts>
struct TypeList {
    static constexpr std::size_t size = sizeof...(Ts);

    template <std::size_t N>
    using at = typename detail::at<N, Ts...>::type;

    template <typename T>
    static constexpr bool contains = detail::contains<T, Ts...>::value;

    template <typename T>
    static constexpr std::size_t index_of = detail::index_of<T, Ts...>::value;

    template <typename T>
    using push_back = TypeList<Ts..., T>;

    template <typename T>
    using push_front = TypeList<T, Ts...>;
};

int main() {
    using L = TypeList<int, double, char>;

    static_assert(L::size == 3);
    static_assert(TypeList<>::size == 0);

    static_assert(std::is_same_v<L::at<0>, int>);
    static_assert(std::is_same_v<L::at<1>, double>);
    static_assert(std::is_same_v<L::at<2>, char>);

    static_assert(L::contains<int>);
    static_assert(L::contains<double>);
    static_assert(L::contains<char>);
    static_assert(!L::contains<float>);

    static_assert(L::index_of<int>    == 0);
    static_assert(L::index_of<double> == 1);
    static_assert(L::index_of<char>   == 2);

    using LB = L::push_back<float>;
    static_assert(std::is_same_v<LB, TypeList<int, double, char, float>>);

    using LF = L::push_front<float>;
    static_assert(std::is_same_v<LF, TypeList<float, int, double, char>>);

    using L2 = TypeList<>::push_back<int>::push_back<double>::push_front<char>;
    static_assert(std::is_same_v<L2, TypeList<char, int, double>>);

    std::cout << "TypeList: все static_assert успешно прошли.\n";
    return 0;
}
