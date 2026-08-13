#pragma once 

namespace si
{
	template<typename T>
	concept Arithmetic = std::integral<T> || std::floating_point<T>;

	// Dimension

	template<int T, int L, int M, int I, int Th, int N, int J>
	struct Dimension
	{
		// Exponents for base dimensions 
		// Holds exponents for:
		// T: Time
		// L: Length
		// M: Mass
		// I: Electric Current
		// Th: Thermodynamic Temperature
		// N: Amount of Substance
		// J: Luminous Intensity
	};

	// Unit

	template<typename Dim, typename Ratio>
	struct Unit
	{
		using dimension = Dim;
		using ratio = Ratio;

		constexpr Unit() = default;
	};

	// Quantity

	template<typename Dim, Arithmetic Rep>
	struct quantity
	{
		static_assert(sizeof(quantity) == sizeof(Rep), "Quantity size must be equal to underlying representation size");

		Rep value{};

		constexpr quantity() = default;
		constexpr quantity(Rep v)
			: value{ v }
		{
		}

		template<typename OtherRep>
		constexpr explicit quantity(const quantity<Dim, OtherRep>& other)
			: value{ static_cast<Rep>(other.value) }
		{
		}

		template<typename Ratio>
		constexpr quantity(const Unit<Dim, Ratio, Rep>& unit)
			: value{ unit.value * static_cast<Rep>(Ratio::num) / static_cast<Rep>(Ratio::den) }
		{
		}
	};

	// Quantity addition and subtraction

	template<typename Dim, Arithmetic Rep1, Arithmetic Rep2>
	constexpr auto operator+(const quantity<Dim, Rep1>& lhs, const quantity<Dim, Rep2>& rhs)
	{
		using CommonRep = std::common_type_t<Rep1, Rep2>;
		return quantity<Dim, CommonRep>{ static_cast<CommonRep>(lhs.value) + static_cast<CommonRep>(rhs.value) };
	}

	template<typename Dim, Arithmetic Rep1, Arithmetic Rep2>
	constexpr auto operator-(const quantity<Dim, Rep1>& lhs, const quantity<Dim, Rep2>& rhs)
	{
		using CommonRep = std::common_type_t<Rep1, Rep2>;
		return quantity<Dim, CommonRep>{ static_cast<CommonRep>(lhs.value) - static_cast<CommonRep>(rhs.value) };
	}


	// Quantity multiplication

	template<typename Dim1, typename Dim2>
	struct DimMultiply;

	template<
		int T1, int L1, int M1, int I1, int Th1, int N1, int J1,
		int T2, int L2, int M2, int I2, int Th2, int N2, int J2>
	struct DimMultiply<
		Dimension<T1, L1, M1, I1, Th1, N1, J1>,
		Dimension<T2, L2, M2, I2, Th2, N2, J2>>
	{
		using ResultDim = Dimension<T1 + T2, L1 + L2, M1 + M2, I1 + I2, Th1 + Th2, N1 + N2, J1 + J2>;
	};

	template<typename Dim1, typename Dim2, Arithmetic Rep1, Arithmetic Rep2>
	constexpr auto operator*(const quantity<Dim1, Rep1>& lhs, const quantity<Dim2, Rep2>& rhs)
		-> quantity<typename DimMultiply<Dim1, Dim2>::ResultDim, std::common_type_t<Rep1, Rep2>>
	{
		using CommonRep = std::common_type_t<Rep1, Rep2>;
		return { static_cast<CommonRep>(lhs.value) * static_cast<CommonRep>(rhs.value) };
	}

	// Quantity division

	template<typename Dim1, typename Dim2>
	struct DimDivide;

	template<
		int T1, int L1, int M1, int I1, int Th1, int N1, int J1,
		int T2, int L2, int M2, int I2, int Th2, int N2, int J2>
	struct DimDivide<
		Dimension<T1, L1, M1, I1, Th1, N1, J1>,
		Dimension<T2, L2, M2, I2, Th2, N2, J2>>
	{
		using ResultDim = Dimension<T1 - T2, L1 - L2, M1 - M2, I1 - I2, Th1 - Th2, N1 - N2, J1 - J2>;
	};

	template<typename Dim1, typename Dim2, Arithmetic Rep1, Arithmetic Rep2>
	constexpr auto operator/(const quantity<Dim1, Rep1>& lhs, const quantity<Dim2, Rep2>& rhs)
		-> quantity<typename DimDivide<Dim1, Dim2>::ResultDim, std::common_type_t<Rep1, Rep2>>
	{
		using CommonRep = std::common_type_t<Rep1, Rep2>;
		return { static_cast<CommonRep>(lhs.value) / static_cast<CommonRep>(rhs.value) };
	}

	// Quanity multiplication and division by scalar

	template<typename Dim, Arithmetic Rep1, Arithmetic Rep2>
	constexpr auto operator*(const quantity<Dim, Rep1>& qty, Rep2 scalar)
		-> quantity<Dim, std::common_type_t<Rep1, Rep2>>
	{
		using CommonRep = std::common_type_t<Rep1, Rep2>;
		return { static_cast<CommonRep>(qty.value) * static_cast<CommonRep>(scalar) };
	}

	template<typename Dim, Arithmetic RepQ, Arithmetic RepS>
	constexpr auto operator*(RepS scalar, const quantity<Dim, RepQ>& qty)
		-> quantity<Dim, std::common_type_t<RepQ, RepS>>
	{
		using CommonRep = std::common_type_t<RepQ, RepS>;
		return { static_cast<CommonRep>(qty.value) * static_cast<CommonRep>(scalar) };
	}

	template<typename Dim, Arithmetic Rep1, Arithmetic Rep2>
	constexpr auto operator/(const quantity<Dim, Rep1>& qty, Rep2 scalar)
		-> quantity<Dim, std::common_type_t<Rep1, Rep2>>
	{
		using CommonRep = std::common_type_t<Rep1, Rep2>;
		return { static_cast<CommonRep>(qty.value) / static_cast<CommonRep>(scalar) };
	}

	template<typename Dim, Arithmetic RepQ, Arithmetic RepS>
	constexpr auto operator/(RepS scalar, const quantity<Dim, RepQ>& qty)
		-> quantity<Dim, std::common_type_t<RepQ, RepS>>
	{
		using CommonRep = std::common_type_t<RepQ, RepS>;
		return { static_cast<CommonRep>(qty.value) / static_cast<CommonRep>(scalar) };
	}

	// Quantity from Unit and scalar

	template<typename Unit, Arithmetic Rep>
	constexpr auto operator*(Rep scalar, Unit)
		-> quantity<typename Unit::dimension, Rep>
	{
		return { scalar * Unit::ratio::num / Unit::ratio::den };
	}

	// Base Units
	using time = Dimension<1, 0, 0, 0, 0, 0, 0>;
	using length = Dimension<0, 1, 0, 0, 0, 0, 0>;
	using mass = Dimension<0, 0, 1, 0, 0, 0, 0>;
	using electric_current = Dimension<0, 0, 0, 1, 0, 0, 0>;
	using thermodynamic_temperature = Dimension<0, 0, 0, 0, 1, 0, 0>;
	using amount_substance = Dimension<0, 0, 0, 0, 0, 1, 0>;
	using luminous_intensity = Dimension<0, 0, 0, 0, 0, 0, 1>;

	// Derived Units
	using velocity = Dimension<-1, 1, 0, 0, 0, 0, 0>; // length / time
	using acceleration = Dimension<-2, 1, 0, 0, 0, 0, 0>; // length / time^2


	// Measurement Units

	using second = Unit<time, std::ratio<1>>;
	using minute = Unit<time, std::ratio<60>>;
	using hour = Unit<time, std::ratio<3600>>;

	using meter = Unit<length, std::ratio<1>>;
	using kilometer = Unit<length, std::kilo>;

	using gram = Unit<mass, std::milli>;
	using kilogram = Unit<mass, std::ratio<1>>;
	using tonne = Unit<mass, std::kilo>;

	namespace literals
	{
		// Literal operators
#define DEFINE_SI_LITERAL_OPERATOR(unit_name, unit_type)														\
	constexpr auto operator"" _##unit_name(long double value)													\
	{																											\
		return si::quantity<si::unit_type, long double>{ value };												\
	}																											\
	constexpr auto operator"" _##unit_name(unsigned long long value)											\
	{																											\
		return si::quantity<si::unit_type, unsigned long long>{ value };										\
	}																											\
	constexpr auto operator"" _##unit_name##_f(long double  value)												\
	{																											\
		return si::quantity<si::unit_type, float>{ static_cast<float>(value) };									\
	}																											\
	constexpr auto operator"" _##unit_name##_d(long double  value)												\
	{																											\
		return si::quantity<si::unit_type, double>{ static_cast<double>(value) };								\
	}

		DEFINE_SI_LITERAL_OPERATOR(s, time)
			DEFINE_SI_LITERAL_OPERATOR(min, time)
			DEFINE_SI_LITERAL_OPERATOR(h, time)

			DEFINE_SI_LITERAL_OPERATOR(m, length)
			DEFINE_SI_LITERAL_OPERATOR(km, length)

			DEFINE_SI_LITERAL_OPERATOR(kg, mass)
	}
}

void testSI()
{
	{
		si::quantity<si::time, double> time1{ 5.0 };
		si::quantity<si::time, double> time2{ 3.0 };
		si::quantity<si::time, double> time3{ time1.value + time2.value };
		si::quantity<si::time, double> time4{ time1.value - time2.value };
	}

	{
		si::quantity<si::length, double> distance{ 10.0 };
		si::quantity<si::time, double> time{ 5.0 };
		auto speed = distance / time;
		auto accel = distance / (time * time);
	}

	{
		auto weight1 = 2.0 * si::kilogram{};
		auto weigth2 = 0.5 * si::tonne{};
		auto weigth3 = weight1 + weigth2;
	}

	{
		constexpr auto distance = 100.0 * si::kilometer{};
		constexpr auto time = 2.0 * si::hour{};
		constexpr auto speed = distance / time;
	}

	{
		using namespace si::literals;

		auto distance = 500.0_m;
		auto time = 2.0_s;
		auto speed = distance / time;

		auto mass1 = 2.0f * si::kilogram{}; // Floating point 
		auto mass2 = 500.0_kg;              // Long double 
		auto x = mass1 + mass2;				// Error: Missmatch of underlying types

		auto dist2 = 1.0f * si::kilometer{};
		auto dist3 = dist2 + distance;
		auto dist4 = distance * 2;
		auto dist4 = 2.0 * distance;

		auto time2 = 120_min + 1.0_h;
		si::quantity<si::time, float> x{ si::quantity<si::time, double>{ 300.0 } };
		si::quantity<si::time, float> y = 300.0_s_f;
	}

	{
		using namespace si::literals;

		si::quantity<si::length, double> x1{ 1000.0 };
		si::quantity<si::length, double> x2 = 1000.0;
		si::quantity<si::length, double> x3{ 1000.0_m };
		auto x4 = 1000.0_m_d;
		auto x6 = 1000.0 * si::meter{};
		auto x7 = 1.0 * si::kilometer{};
		auto x8 = 1000.0 * si::Unit<si::length, std::ratio<1>>{};

		// check if all types are the same
		static_assert(std::is_same_v<si::quantity<si::length, double>, decltype(x2)>);
		static_assert(std::is_same_v<si::quantity<si::length, double>, decltype(x3)>);
		static_assert(std::is_same_v<si::quantity<si::length, double>, decltype(x4)>);
		static_assert(std::is_same_v<si::quantity<si::length, double>, decltype(x6)>);
		static_assert(std::is_same_v<si::quantity<si::length, double>, decltype(x7)>);
		static_assert(std::is_same_v<si::quantity<si::length, double>, decltype(x8)>);

	}