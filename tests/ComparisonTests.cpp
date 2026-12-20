#include "ComparisonTests.h"

#include "TestTypes.h"
#include "TestUtilities.h"
#include "tiny/optional.h"


namespace
{

#ifdef __cpp_lib_three_way_comparison
// Basically the same as std::compare_three_way, but without the annoying std::three_way_comparable_with constraint,
// which forbids e.g. `std::compare_three_way(std::optional<int>{}, tiny::optional<int>{})`, although the
// expression `std::optional<int>{} <=> tiny::optional<int>{}` is valid and compiles.
// See https://stackoverflow.com/a/66938093/3740047 for more details.
struct my_compare_three_way
{
  template <class T, class U>
  constexpr auto operator()(T const & lhs, U const & rhs) const
  {
    return lhs <=> rhs;
  }
};
#endif


template <class Opt1, class Opt2, class Val1, class Val2, class Comparer>
void TestCompareOptWithOpt(Val1 val1, Val2 val2, Comparer comparer)
{
  std::cout << "\tComparison '" << typeid(Comparer).name() << "':\n\t\tOpt1='" << typeid(Opt1).name() << "' and Opt2='"
            << typeid(Opt2).name() << "'\n\t\tval1='" << val1 << "' and val2='" << val2 << "'" << std::endl;

  Opt1 const opt1{val1};
  Opt2 const opt2{val2};
  std::optional<typename Opt1::value_type> const std1{val1};
  std::optional<typename Opt2::value_type> const std2{val2};

  // Work around some miscompilation bug seen in clang 20.1.4 and 21.1.3 on Windows with
  // the flags "-std=c++20 -O3 -DNDEBUG -ffast-math" for the call
  // (TestCompareOptWithOpt<std::optional<int>, std::optional<double>>(42, NaN, comparer), ...)
  // The compilation succeeds, but the ASSERTs fail. 
  // I guess it has something to do with the use of a NaN and -ffast-math; this is notoriously broken.
  // Adding the following dummy line works around the issue for some reason.
#if defined(TINY_OPTIONAL_CLANG_BUILD) && (__clang_major__ == 20 || __clang_major__ == 21) && defined(__FAST_MATH__) && defined(NDEBUG)
  [[maybe_unused]] auto volatile const dummy = (comparer(opt1, opt2) < 0 ? "<" : comparer(opt1, opt2) > 0 ? ">" : "==");
#endif

  ASSERT_TRUE(comparer(opt1, opt2) == comparer(std1, std2));
  ASSERT_TRUE(comparer(opt2, opt1) == comparer(std2, std1));
}


template <class Opt1, class Val1, class Val2, class Comparer>
void TestCompareOptWithValue(Val1 val1, Val2 val2, Comparer comparer)
{
  std::cout << "\tComparison '" << typeid(Comparer).name() << "':\n\t\tOpt1='" << typeid(Opt1).name() << "'\n\t\tval1='"
            << val1 << "' and val2='" << val2 << "'" << std::endl;

  Opt1 const opt1{val1};
  std::optional<typename Opt1::value_type> const std1{val1};

  ASSERT_TRUE(comparer(opt1, val2) == comparer(std1, val2));
  ASSERT_TRUE(comparer(val2, opt1) == comparer(val2, std1));
}


struct TrackedPrice
{
  int ticks = 0;

  friend bool operator==(TrackedPrice lhs, TrackedPrice rhs) noexcept
  {
    return lhs.ticks == rhs.ticks;
  }

  friend bool operator!=(TrackedPrice lhs, TrackedPrice rhs) noexcept
  {
    return lhs.ticks != rhs.ticks;
  }
};

struct ManipWithEquals
{
  inline static int equalsCalls = 0;
  inline static int isEmptyCalls = 0;

  static bool is_empty(TrackedPrice const & p) noexcept
  {
    ++isEmptyCalls;
    return p.ticks == 0;
  }

  static void init_empty_flag(TrackedPrice & p) noexcept
  {
    ::new (std::addressof(p)) TrackedPrice{0};
  }

  static void invalidate_empty_flag(TrackedPrice & p) noexcept
  {
    p.~TrackedPrice();
  }

  static bool equals(TrackedPrice const & lhs, TrackedPrice const & rhs) noexcept
  {
    ++equalsCalls;
    return lhs.ticks == rhs.ticks;
  }
};

struct ManipMultiEmptyNoEquals
{
  static bool is_empty(TrackedPrice const & p) noexcept
  {
    return p.ticks <= 0;
  }

  static void init_empty_flag(TrackedPrice & p) noexcept
  {
    static int nextEmpty = -1;
    ::new (std::addressof(p)) TrackedPrice{nextEmpty--};
  }

  static void invalidate_empty_flag(TrackedPrice & p) noexcept
  {
    p.~TrackedPrice();
  }
};

struct RegisteredPrice
{
  int ticks = 0;

  friend bool operator==(RegisteredPrice lhs, RegisteredPrice rhs) noexcept
  {
    return lhs.ticks == rhs.ticks;
  }
};

struct WrapperWithRegisteredPrice
{
  int other = 0;
  RegisteredPrice price;

  friend bool operator==(WrapperWithRegisteredPrice const & lhs, WrapperWithRegisteredPrice const & rhs) noexcept
  {
    return lhs.other == rhs.other && lhs.price == rhs.price;
  }

  friend bool operator!=(WrapperWithRegisteredPrice const & lhs, WrapperWithRegisteredPrice const & rhs) noexcept
  {
    return !(lhs == rhs);
  }
};

struct PairWithIntFlag
{
  int other;
  int flag;

  friend bool operator==(PairWithIntFlag const & lhs, PairWithIntFlag const & rhs) noexcept
  {
    return lhs.other == rhs.other && lhs.flag == rhs.flag;
  }

  friend bool operator!=(PairWithIntFlag const & lhs, PairWithIntFlag const & rhs) noexcept
  {
    return !(lhs == rhs);
  }
};

struct PairWithPtrFlag
{
  int other;
  int * ptr;

  friend bool operator==(PairWithPtrFlag const & lhs, PairWithPtrFlag const & rhs) noexcept
  {
    return lhs.other == rhs.other && lhs.ptr == rhs.ptr;
  }

  friend bool operator!=(PairWithPtrFlag const & lhs, PairWithPtrFlag const & rhs) noexcept
  {
    return !(lhs == rhs);
  }
};
} // namespace


template <>
struct tiny::optional_flag_manipulator<RegisteredPrice>
{
  inline static int equalsCalls = 0;

  static bool is_empty(RegisteredPrice const & p) noexcept
  {
    return p.ticks == 0;
  }

  static void init_empty_flag(RegisteredPrice & p) noexcept
  {
    ::new (std::addressof(p)) RegisteredPrice{0};
  }

  static void invalidate_empty_flag(RegisteredPrice & p) noexcept
  {
    p.~RegisteredPrice();
  }

  static bool equals(RegisteredPrice const & lhs, RegisteredPrice const & rhs) noexcept
  {
    ++equalsCalls;
    return lhs.ticks == rhs.ticks;
  }
};


// Some comparison tests involving NaNs fail for gcc <=10 and >=15 with -ffast-math, C++20, and optimizations enabled.
// fast-math is quite problematic for reproducible results, so there does not seem to be a defect in the tiny::optional
// library, and certainly not with the sentinel used within tiny::optional. Instead, the optimizer is giving
// inconsistent results. Thus, simply disable the tests for these cases.
#if !defined(TINY_OPTIONAL_GCC_BUILD) || (__GNUC__ >= 11 && __GNUC__ < 15)                                             \
    || (!defined(__FAST_MATH__) && !defined(TINY_OPTIONAL_CPP20))
  #define TINY_OPTIONAL_ENABLE_NAN_COMPARISON_TESTS
#endif


void test_Comparisons()
{
  auto const runAllComparisons = [](auto &&... comparer) {
    // Basic comparisons.
    (TestCompareOptWithOpt<tiny::optional<int>, tiny::optional<int>>(42, 42, comparer), ...);
    (TestCompareOptWithOpt<tiny::optional<int>, tiny::optional<int>>(42, 999, comparer), ...);
    (TestCompareOptWithOpt<tiny::optional<int>, tiny::optional<int>>(42, 1, comparer), ...);

    // One optional has a sentinel value.
    (TestCompareOptWithOpt<tiny::optional<int>, tiny::optional<int, 1>>(42, 42, comparer), ...);
    (TestCompareOptWithOpt<tiny::optional<int>, tiny::optional<int, 1>>(42, 999, comparer), ...);

    // The 1st contains '1' which is the sentinel of the 2nd.
    (TestCompareOptWithOpt<tiny::optional<int>, tiny::optional<int, 1>>(1, 42, comparer), ...);

    // Both optionals are empty
    (TestCompareOptWithOpt<tiny::optional<int>, tiny::optional<int>>(std::nullopt, std::nullopt, comparer), ...);
    (TestCompareOptWithOpt<tiny::optional<int>, tiny::optional<int, 1>>(std::nullopt, std::nullopt, comparer), ...);

    // One optional is empty
    (TestCompareOptWithOpt<tiny::optional<int>, tiny::optional<int>>(42, std::nullopt, comparer), ...);
    (TestCompareOptWithOpt<tiny::optional<int>, tiny::optional<int, 1>>(1, std::nullopt, comparer), ...);

    // Comparison between distinct payload types.
    (TestCompareOptWithOpt<tiny::optional<int>, tiny::optional<double>>(42, 42.0, comparer), ...);
    (TestCompareOptWithOpt<tiny::optional<int>, tiny::optional<double>>(42, 999.0, comparer), ...);
    (TestCompareOptWithOpt<tiny::optional<float>, tiny::optional<double>>(42.0f, 999.0, comparer), ...);

    // Comparison between tiny::optional and std::optional
    (TestCompareOptWithOpt<tiny::optional<int>, std::optional<int>>(42, 42, comparer), ...);
    (TestCompareOptWithOpt<tiny::optional<int>, std::optional<int>>(42, 999, comparer), ...);
    (TestCompareOptWithOpt<tiny::optional<int, 1>, std::optional<int>>(42, 1, comparer), ...);
    (TestCompareOptWithOpt<tiny::optional<int>, std::optional<int>>(std::nullopt, std::nullopt, comparer), ...);
    (TestCompareOptWithOpt<tiny::optional<int>, std::optional<int>>(42, std::nullopt, comparer), ...);
    (TestCompareOptWithOpt<tiny::optional<int>, std::optional<int>>(std::nullopt, 42, comparer), ...);

    // Comparison between tiny/std::optional and tiny::optional_sentinel_via_type.
    // clang-format off
    (TestCompareOptWithOpt<tiny::optional<int>, tiny::optional_sentinel_via_type<int, std::integral_constant<int, 1>>>(42, 43, comparer), ...);
    (TestCompareOptWithOpt<std::optional<int>, tiny::optional_sentinel_via_type<int, std::integral_constant<int, 1>>>(42, 43, comparer), ...);
    // clang-format on

    // Comparison between tiny/std::optional and tiny::optional_aip.
    (TestCompareOptWithOpt<tiny::optional<int>, tiny::optional_aip<int>>(42, 43, comparer), ...);
    (TestCompareOptWithOpt<std::optional<int>, tiny::optional_aip<int>>(42, 43, comparer), ...);

    // Comparisons with std::nullopt
    (TestCompareOptWithValue<tiny::optional<int>>(42, std::nullopt, comparer), ...);
    (TestCompareOptWithValue<tiny::optional<int>>(std::nullopt, std::nullopt, comparer), ...);

    // Comparisons with a value of the same type as the payload
    (TestCompareOptWithValue<tiny::optional<int>>(42, 42, comparer), ...);
    (TestCompareOptWithValue<tiny::optional<int>>(42, 999, comparer), ...);
    (TestCompareOptWithValue<tiny::optional<int>>(std::nullopt, 42, comparer), ...);

    // Comparisons with a value of a different type than the payload
    (TestCompareOptWithValue<tiny::optional<int>>(42, 42.0, comparer), ...);
    (TestCompareOptWithValue<tiny::optional<int>>(42, 999.0, comparer), ...);

    // Comparisons involving partially ordered values.
#ifdef TINY_OPTIONAL_ENABLE_NAN_COMPARISON_TESTS
    static constexpr double NaN = std::numeric_limits<double>::quiet_NaN();
    (TestCompareOptWithOpt<tiny::optional<double>, tiny::optional<double>>(42, NaN, comparer), ...);
    (TestCompareOptWithOpt<tiny::optional<double>, tiny::optional<double>>(NaN, NaN, comparer), ...);
    (TestCompareOptWithOpt<tiny::optional<double>, tiny::optional<double>>(std::nullopt, NaN, comparer), ...);
    (TestCompareOptWithValue<tiny::optional<double>>(42, NaN, comparer), ...);
    (TestCompareOptWithValue<tiny::optional<double>>(NaN, NaN, comparer), ...);
    (TestCompareOptWithValue<tiny::optional<double>>(std::nullopt, NaN, comparer), ...);
#endif

    // Comparisons for optional_sentinel_via_type.
    using OptionalIntViaType = tiny::optional_sentinel_via_type<int, std::integral_constant<int, 1>>;
    (TestCompareOptWithOpt<OptionalIntViaType, OptionalIntViaType>(42, 43, comparer), ...);
    (TestCompareOptWithOpt<OptionalIntViaType, tiny::optional_sentinel_via_type<double, TestDoubleValue>>(
         42,
         43,
         comparer),
     ...);
    (TestCompareOptWithValue<OptionalIntViaType>(42, 999, comparer), ...);
    (TestCompareOptWithValue<OptionalIntViaType>(42, std::nullopt, comparer), ...);

    // Rough cross check that the tests also work with std::optional
    (TestCompareOptWithOpt<std::optional<int>, std::optional<int>>(42, 42, comparer), ...);
    (TestCompareOptWithOpt<std::optional<int>, std::optional<double>>(42, 999.0, comparer), ...);
    (TestCompareOptWithOpt<std::optional<int>, std::optional<int>>(42, std::nullopt, comparer), ...);
    (TestCompareOptWithValue<std::optional<int>>(42, 999, comparer), ...);
    (TestCompareOptWithValue<std::optional<int>>(std::nullopt, 42, comparer), ...);
    (TestCompareOptWithValue<std::optional<int>>(42, std::nullopt, comparer), ...);

#ifdef TINY_OPTIONAL_ENABLE_NAN_COMPARISON_TESTS
    (TestCompareOptWithOpt<std::optional<int>, std::optional<double>>(42, NaN, comparer), ...);
#endif
  };


  // clang-format off
  runAllComparisons(
      std::equal_to<>(),
      std::not_equal_to<>(),
      std::less<>(),
      std::less_equal<>(),
      std::greater<>(),
      std::greater_equal<>()
#ifdef __cpp_lib_three_way_comparison
      , my_compare_three_way()
#endif
  );
  // clang-format on

  //====================================================================================
  // Direct equality fast-path and edge-case tests
  //====================================================================================

  // Built-in unused-bit sentinel: bool
  {
    auto const checkBool = [](auto v1, auto v2) {
      tiny::optional<bool> const o1{v1};
      tiny::optional<bool> const o2{v2};
      std::optional<bool> const s1{v1};
      std::optional<bool> const s2{v2};
      ASSERT_TRUE((o1 == o2) == (s1 == s2));
      ASSERT_TRUE((o1 != o2) == (s1 != s2));
      ASSERT_TRUE((o2 == o1) == (s2 == s1));
      ASSERT_TRUE((o2 != o1) == (s2 != s1));
    };

    checkBool(std::nullopt, std::nullopt);
    checkBool(std::nullopt, false);
    checkBool(std::nullopt, true);
    checkBool(false, false);
    checkBool(false, true);
    checkBool(true, true);

    tiny::optional<bool> const emptyBool;
    ASSERT_FALSE(emptyBool == false);
    ASSERT_FALSE(emptyBool == true);
    ASSERT_TRUE(emptyBool != false);
    ASSERT_TRUE(emptyBool != true);

    tiny::optional<bool const> const cb1{true};
    tiny::optional<bool const> const cb2{true};
    tiny::optional<bool const> const cbEmpty;
    ASSERT_TRUE(cb1 == cb2);
    ASSERT_FALSE(cb1 != cb2);
    ASSERT_FALSE(cb1 == cbEmpty);
    ASSERT_TRUE(cbEmpty == cbEmpty);
  }

  // Built-in unused-bit sentinel: pointers (object and function pointers)
  {
    int a = 1;
    int b = 2;
    auto const checkPtr = [](auto v1, auto v2) {
      tiny::optional<int *> const o1{v1};
      tiny::optional<int *> const o2{v2};
      std::optional<int *> const s1{v1};
      std::optional<int *> const s2{v2};
      ASSERT_TRUE((o1 == o2) == (s1 == s2));
      ASSERT_TRUE((o1 != o2) == (s1 != s2));
      ASSERT_TRUE((o2 == o1) == (s2 == s1));
      ASSERT_TRUE((o2 != o1) == (s2 != s1));
    };

    checkPtr(std::nullopt, std::nullopt);
    checkPtr(std::nullopt, nullptr);
    checkPtr(std::nullopt, &a);
    checkPtr(nullptr, nullptr);
    checkPtr(nullptr, &a);
    checkPtr(&a, &a);
    checkPtr(&a, &b);

    tiny::optional<int *> const emptyPtr;
    tiny::optional<int *> const nullPtr{nullptr};
    ASSERT_FALSE(emptyPtr == nullptr);
    ASSERT_TRUE(emptyPtr != nullptr);
    ASSERT_TRUE(nullPtr == nullptr);
    ASSERT_FALSE(nullPtr != nullptr);

    // Function pointers
    tiny::optional<TestFuncPtr> const fpEmpty;
    tiny::optional<TestFuncPtr> const fp1{&TestFunc1};
    tiny::optional<TestFuncPtr> const fp2{&TestFunc2};
    ASSERT_TRUE(fpEmpty == fpEmpty);
    ASSERT_FALSE(fpEmpty == fp1);
    ASSERT_TRUE(fp1 == fp1);
    ASSERT_FALSE(fp1 == fp2);
    ASSERT_TRUE(fp1 != fp2);
  }

  // Swallowed sentinel (AssignmentFlagManipulator): integral, enum, pointer
  {
    tiny::optional<int, 0> const e1;
    tiny::optional<int, 0> const e2;
    tiny::optional<int, 0> const v1{42};
    tiny::optional<int, 0> const v2{42};
    tiny::optional<int, 0> const v3{-7};
    ASSERT_TRUE(e1 == e2);
    ASSERT_FALSE(e1 != e2);
    ASSERT_FALSE(e1 == v1);
    ASSERT_TRUE(e1 != v1);
    ASSERT_TRUE(v1 == v2);
    ASSERT_FALSE(v1 != v2);
    ASSERT_FALSE(v1 == v3);
    ASSERT_TRUE(v1 != v3);

    // Comparing empty optional with its own swallowed sentinel value MUST return false.
    ASSERT_FALSE(e1 == 0);
    ASSERT_FALSE(0 == e1);
    ASSERT_TRUE(e1 != 0);
    ASSERT_TRUE(0 != e1);

    // Comparing optionals with different sentinels must NOT use direct raw comparison.
    tiny::optional<int, 1> const otherEmpty;
    tiny::optional<int, 1> const otherZero{0};
    ASSERT_TRUE(e1 == otherEmpty);
    ASSERT_FALSE(e1 != otherEmpty);
    ASSERT_FALSE(e1 == otherZero);
    ASSERT_TRUE(e1 != otherZero);

    // Pointer with nullptr as swallowed sentinel
    int x = 1;
    int y = 2;
    tiny::optional<int *, nullptr> const pe1;
    tiny::optional<int *, nullptr> const pe2;
    tiny::optional<int *, nullptr> const px{&x};
    tiny::optional<int *, nullptr> const py{&y};
    ASSERT_TRUE(pe1 == pe2);
    ASSERT_FALSE(pe1 == px);
    ASSERT_TRUE(px == px);
    ASSERT_FALSE(px == py);
    ASSERT_FALSE(pe1 == nullptr);
    ASSERT_TRUE(pe1 != nullptr);

    // Enum with swallowed sentinel
    tiny::optional<ScopedEnum, ScopedEnum::vend> const ee1;
    tiny::optional<ScopedEnum, ScopedEnum::vend> const ee2;
    tiny::optional<ScopedEnum, ScopedEnum::vend> const ev1{ScopedEnum::v1};
    tiny::optional<ScopedEnum, ScopedEnum::vend> const ev2{ScopedEnum::v2};
    ASSERT_TRUE(ee1 == ee2);
    ASSERT_FALSE(ee1 == ev1);
    ASSERT_TRUE(ev1 == ev1);
    ASSERT_FALSE(ev1 == ev2);
    ASSERT_FALSE(ee1 == ScopedEnum::vend);
    ASSERT_TRUE(ee1 != ScopedEnum::vend);

    // const / volatile payloads with swallowed sentinel
    tiny::optional<int const, 0> const ci1{5};
    tiny::optional<int const, 0> const ci2{5};
    tiny::optional<int const, 0> const ciEmpty;
    ASSERT_TRUE(ci1 == ci2);
    ASSERT_FALSE(ci1 == ciEmpty);
    ASSERT_TRUE(ciEmpty == ciEmpty);

    tiny::optional<int volatile, 0> const vi1{5};
    tiny::optional<int volatile, 0> const vi2{5};
    tiny::optional<int volatile, 0> const viEmpty;
    ASSERT_TRUE(vi1 == vi2);
    ASSERT_FALSE(vi1 == viEmpty);
    ASSERT_TRUE(viEmpty == viEmpty);
  }

  // Floating-point MUST NOT use bitwise equality (-0.0 == +0.0, NaN != NaN, nullopt == nullopt)
  {
    tiny::optional<double> const negZero{-0.0};
    tiny::optional<double> const posZero{+0.0};
    tiny::optional<double> const dEmpty;
    ASSERT_TRUE(negZero == posZero);
    ASSERT_FALSE(negZero != posZero);
    ASSERT_TRUE(dEmpty == dEmpty);
    ASSERT_FALSE(dEmpty != dEmpty);
    ASSERT_FALSE(dEmpty == posZero);

    tiny::optional<float> const fNegZero{-0.0f};
    tiny::optional<float> const fPosZero{+0.0f};
    tiny::optional<float> const fEmpty;
    ASSERT_TRUE(fNegZero == fPosZero);
    ASSERT_FALSE(fNegZero != fPosZero);
    ASSERT_TRUE(fEmpty == fEmpty);

    tiny::optional_sentinel_via_type<double, TestDoubleValue> const dsNegZero{-0.0};
    tiny::optional_sentinel_via_type<double, TestDoubleValue> const dsPosZero{+0.0};
    tiny::optional_sentinel_via_type<double, TestDoubleValue> const dsEmpty;
    ASSERT_TRUE(dsNegZero == dsPosZero);
    ASSERT_FALSE(dsNegZero != dsPosZero);
    ASSERT_TRUE(dsEmpty == dsEmpty);
    ASSERT_FALSE(dsEmpty == 42.0);
  }

  // Member-pointer decomposition MUST NOT use FlagManipulator::equals (other members must be compared!)
  {
    tiny::optional<PairWithIntFlag, &PairWithIntFlag::flag, 0> const p1{PairWithIntFlag{10, 1}};
    tiny::optional<PairWithIntFlag, &PairWithIntFlag::flag, 0> const p2{PairWithIntFlag{20, 1}};
    tiny::optional<PairWithIntFlag, &PairWithIntFlag::flag, 0> const p3{PairWithIntFlag{10, 1}};
    tiny::optional<PairWithIntFlag, &PairWithIntFlag::flag, 0> const pEmpty1;
    tiny::optional<PairWithIntFlag, &PairWithIntFlag::flag, 0> const pEmpty2;
    ASSERT_FALSE(p1 == p2);
    ASSERT_TRUE(p1 != p2);
    ASSERT_TRUE(p1 == p3);
    ASSERT_FALSE(p1 != p3);
    ASSERT_TRUE(pEmpty1 == pEmpty2);
    ASSERT_FALSE(pEmpty1 != pEmpty2);
    ASSERT_FALSE(p1 == pEmpty1);

    int target = 99;
    tiny::optional<PairWithPtrFlag, &PairWithPtrFlag::ptr> const pp1{PairWithPtrFlag{10, &target}};
    tiny::optional<PairWithPtrFlag, &PairWithPtrFlag::ptr> const pp2{PairWithPtrFlag{20, &target}};
    tiny::optional<PairWithPtrFlag, &PairWithPtrFlag::ptr> const ppEmpty;
    ASSERT_FALSE(pp1 == pp2);
    ASSERT_TRUE(pp1 != pp2);
    ASSERT_TRUE(ppEmpty == ppEmpty);
    ASSERT_FALSE(pp1 == ppEmpty);

    // Custom optional_flag_manipulator with equals(): used for full-object optional<RegisteredPrice>,
    // but MUST NOT be used for member-pointer optional<WrapperWithRegisteredPrice, &WrapperWithRegisteredPrice::price>.
    tiny::optional_flag_manipulator<RegisteredPrice>::equalsCalls = 0;
    tiny::optional<RegisteredPrice> const rp1{RegisteredPrice{10}};
    tiny::optional<RegisteredPrice> const rp2{RegisteredPrice{10}};
    ASSERT_TRUE(rp1 == rp2);
    ASSERT_FALSE(rp1 != rp2);
    ASSERT_TRUE(tiny::optional_flag_manipulator<RegisteredPrice>::equalsCalls == 2);

    tiny::optional<WrapperWithRegisteredPrice, &WrapperWithRegisteredPrice::price> const wp1{
        WrapperWithRegisteredPrice{1, RegisteredPrice{10}}};
    tiny::optional<WrapperWithRegisteredPrice, &WrapperWithRegisteredPrice::price> const wp2{
        WrapperWithRegisteredPrice{2, RegisteredPrice{10}}};
    ASSERT_FALSE(wp1 == wp2);
    ASSERT_TRUE(wp1 != wp2);
    ASSERT_TRUE(tiny::optional_flag_manipulator<RegisteredPrice>::equalsCalls == 2);
  }

  // Custom FlagManipulator with optional equals() hook vs without equals() hook
  {
    using OptPrice = tiny::optional_inplace<TrackedPrice, ManipWithEquals>;
    OptPrice const empty1;
    OptPrice const empty2;
    OptPrice const p100{TrackedPrice{100}};
    OptPrice const p100b{TrackedPrice{100}};
    OptPrice const p200{TrackedPrice{200}};

    ManipWithEquals::equalsCalls = 0;
    ManipWithEquals::isEmptyCalls = 0;

    ASSERT_TRUE(empty1 == empty2);
    ASSERT_FALSE(empty1 != empty2);
    ASSERT_FALSE(empty1 == p100);
    ASSERT_TRUE(empty1 != p100);
    ASSERT_TRUE(p100 == p100b);
    ASSERT_FALSE(p100 != p100b);
    ASSERT_FALSE(p100 == p200);
    ASSERT_TRUE(p100 != p200);

    // All 8 comparisons above must have gone through ManipWithEquals::equals() without calling is_empty().
    ASSERT_TRUE(ManipWithEquals::equalsCalls == 8);
    ASSERT_TRUE(ManipWithEquals::isEmptyCalls == 0);

    // Comparing with raw TrackedPrice{0} (the sentinel) must still check is_empty() and return false!
    ASSERT_FALSE(empty1 == TrackedPrice{0});
    ASSERT_FALSE(TrackedPrice{0} == empty1);
    ASSERT_TRUE(empty1 != TrackedPrice{0});
    ASSERT_TRUE(ManipWithEquals::equalsCalls == 8);
    ASSERT_TRUE(ManipWithEquals::isEmptyCalls > 0);

    // Custom FlagManipulator WITHOUT equals() where empty state has multiple distinct representations
    // (e.g. any negative value is empty). Must fall back to has_value() + operator==.
    using OptMultiEmpty = tiny::optional_inplace<TrackedPrice, ManipMultiEmptyNoEquals>;
    OptMultiEmpty const me1;
    OptMultiEmpty const me2;
    OptMultiEmpty const mv1{TrackedPrice{10}};
    ASSERT_TRUE(me1 == me2);
    ASSERT_FALSE(me1 != me2);
    ASSERT_FALSE(me1 == mv1);
    ASSERT_TRUE(me1 != mv1);
  }
}
