#pragma once

#include <cmath>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <ranges>
#include <stdexcept>
#include <type_traits>
#include <utility>

#include <UTL/random.hpp>

namespace rw {
    namespace detail {
        template <class T>
        concept RandomInteger = std::integral<T> && !std::same_as<std::remove_cv_t<T>, bool>;

        template <class T>
        concept RandomReal = std::same_as<std::remove_cv_t<T>, float> || std::same_as<std::remove_cv_t<T>, double>;

        template <class V> using vector_component_t = std::remove_cvref_t<decltype(std::declval<V>().x)>;

        template <class V>
        concept Vector2 = requires(V value) {
            value.x;
            value.y;
            requires std::same_as<vector_component_t<V>, std::remove_cvref_t<decltype(value.y)>>;
            requires RandomInteger<vector_component_t<V>> || RandomReal<vector_component_t<V>>;
            V{value.x, value.y};
        };

        template <RandomInteger T> [[nodiscard]] T sample(T min, T max, utl::random::PRNG& engine) {
            if (min > max) {
                throw std::invalid_argument("uniform_int: min must not be greater than max");
            }
            if (min == max) {
                return min;
            }

            return utl::random::UniformIntDistribution<T>{min, max}(engine);
        }

        template <RandomReal T> [[nodiscard]] T sample(T min, T max, utl::random::PRNG& engine) {
            if (!std::isfinite(min) || !std::isfinite(max) || min > max) {
                throw std::invalid_argument("uniform_real: bounds must be finite and min must not exceed max");
            }
            if (min == max) {
                return min;
            }
            if (!std::isfinite(static_cast<T>(max - min))) {
                throw std::overflow_error("uniform_real: interval width is not representable");
            }

            return utl::random::UniformRealDistribution<T>{min, max}(engine);
        }
    }

    class RandomStream {
    public:
        using Engine = utl::random::PRNG;

        RandomStream() : engine_(0) {}
        explicit RandomStream(uint64_t seed) noexcept : engine_(seed) {}

        void seed(uint64_t value) noexcept { engine_.seed(value); }
        void randomize() { engine_.seed(utl::random::entropy_seq()); }

        // Uniform integer distribution on [min, max].
        template <detail::RandomInteger T> [[nodiscard]] T uniform_int(T min, T max) {
            return detail::sample(min, max, engine_);
        }

        // Uniform real distribution on [min; max).
        template <detail::RandomReal T = float> [[nodiscard]] T uniform_real(T min = T{0}, T max = T{1}) {
            return detail::sample(min, max, engine_);
        }

        // Returns true with a chance of (probability * 100)%
        template <detail::RandomReal T = float> [[nodiscard]] bool chance(T probability) {
            if (!std::isfinite(probability)) {
                throw std::invalid_argument("chance: probability must be finite");
            }

            if (probability <= T{0}) {
                return false;
            }

            if (probability >= T{1}) {
                return true;
            }

            return uniform_real<T>() < probability;
        }

        // Requires a non‑empty range with random access and a known size.
        template <class Range>
            requires std::ranges::random_access_range<const Range> && std::ranges::sized_range<const Range>
        [[nodiscard]] size_t index(const Range& items) {
            const auto count = std::ranges::size(items);
            if (count == 0) {
                throw std::invalid_argument("index: range must not be empty");
            }

            return uniform_int<size_t>(0, static_cast<size_t>(count - 1));
        }

        // Returns a reference to the selected element; temporary containers are not accepted.
        template <class Range>
            requires std::ranges::random_access_range<Range> && std::ranges::sized_range<Range> &&
                     std::ranges::random_access_range<const Range> && std::ranges::sized_range<const Range>
        [[nodiscard]] decltype(auto) pick(Range& items) {
            using Difference = std::ranges::range_difference_t<Range>;
            return *(std::ranges::begin(items) + static_cast<Difference>(index(items)));
        }

        // Shuffles the elements in place using the Fisher-Yates shuffle.
        template <std::ranges::random_access_range Range>
            requires std::ranges::sized_range<Range> && std::permutable<std::ranges::iterator_t<Range>>
        void shuffle(Range& items) {
            using Difference = std::ranges::range_difference_t<Range>;

            auto first = std::ranges::begin(items);
            const auto count = static_cast<size_t>(std::ranges::size(items));

            for (size_t remaining = count; remaining > 1; --remaining) {
                const auto last_index = remaining - 1;
                const auto selected = uniform_int<size_t>(0, last_index);

                std::ranges::iter_swap(first + static_cast<Difference>(last_index),
                                       first + static_cast<Difference>(selected));
            }
        }

    private:
        Engine engine_;
    };
}
