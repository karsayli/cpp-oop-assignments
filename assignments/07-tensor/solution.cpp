#ifndef __PROGTEST__
#include <iostream>
#include <sstream>
#include <iomanip>
#include <vector>
#include <memory>
#include <optional>
#include <iterator>
#include <functional>
#include <stdexcept>
#include <type_traits>
#include <cassert>

class CRange
{
  public:
    CRange ( size_t from, size_t to )
      : m_From ( from ), m_To ( to )
    {
      if ( from > to )
        throw std::invalid_argument ( "invalid range" );
    }

    size_t m_From;
    size_t m_To;
};

class CRangeRev
{
  public:
    CRangeRev ( size_t from, size_t to )
      : m_From ( from ), m_To ( to )
    {
      if ( from < to )
        throw std::invalid_argument ( "invalid range" );
    }

    size_t m_From;
    size_t m_To;
};
#endif /* __PROGTEST__ */

struct CSlice
{
  size_t m_Start;
  size_t m_Size;
  int    m_Stride;
  bool   m_Fixed;
};

template <typename T_>
struct CIsFixed
{
  static const size_t value = std::is_integral<typename std::decay<T_>::type>::value ? 1 : 0;
};

template <typename ... Args>
struct CCountFixed;

template <>
struct CCountFixed<>
{
  static const size_t value = 0;
};

template <typename First, typename ... Rest>
struct CCountFixed<First, Rest...>
{
  static const size_t value = CIsFixed<First>::value + CCountFixed<Rest...>::value;
};

template <typename T_, size_t DIM_>
class CTensorView;

template <typename T_, size_t DIM_>
class CTensor
{
  public:
    template <typename ... Sizes>
    CTensor ( const T_ & val, Sizes ... sizes )
    {
      if ( sizeof ... ( sizes ) != DIM_ )
        throw std::invalid_argument ( "invalid dimension" );

      size_t tmp[] = { static_cast<size_t> ( sizes ) ... };

      size_t total = 1;

      for ( size_t i = 0; i < DIM_; ++i )
      {
        m_Dims . push_back ( tmp[i] );
        total *= tmp[i];
      }

      prepareStrides ();
      m_Data . assign ( total, val );
    }

    template <size_t D = DIM_, typename std::enable_if<D == 1, int>::type = 0>
    CTensor ( std::initializer_list<T_> src )
    {
      m_Dims . push_back ( src . size () );
      prepareStrides ();

      for ( const auto & x : src )
        m_Data . push_back ( x );
    }

    template <size_t D = DIM_, typename std::enable_if<D == 2, int>::type = 0>
    CTensor ( std::initializer_list<std::initializer_list<T_>> src )
    {
      m_Dims . push_back ( src . size () );

      size_t cols = 0;

      if ( src . size () )
        cols = src . begin () -> size ();

      m_Dims . push_back ( cols );
      prepareStrides ();

      for ( const auto & row : src )
      {
        if ( row . size () != cols )
          throw std::invalid_argument ( "invalid shape" );

        for ( const auto & x : row )
          m_Data . push_back ( x );
      }
    }

    template <size_t D = DIM_, typename std::enable_if<D == 3, int>::type = 0>
    CTensor ( std::initializer_list<std::initializer_list<std::initializer_list<T_>>> src )
    {
      m_Dims . push_back ( src . size () );

      size_t rows = 0;
      size_t cols = 0;

      if ( src . size () )
      {
        rows = src . begin () -> size ();

        if ( rows )
          cols = src . begin () -> begin () -> size ();
      }

      m_Dims . push_back ( rows );
      m_Dims . push_back ( cols );
      prepareStrides ();

      for ( const auto & matrix : src )
      {
        if ( matrix . size () != rows )
          throw std::invalid_argument ( "invalid shape" );

        for ( const auto & row : matrix )
        {
          if ( row . size () != cols )
            throw std::invalid_argument ( "invalid shape" );

          for ( const auto & x : row )
            m_Data . push_back ( x );
        }
      }
    }

    template <typename ... Idx,
              typename std::enable_if<sizeof ... ( Idx ) == DIM_, int>::type = 0>
    T_ & operator () ( Idx ... idx )
    {
      size_t tmp[] = { static_cast<size_t> ( idx ) ... };
      return m_Data[flatIndex ( tmp )];
    }

    template <typename ... Idx,
              typename std::enable_if<sizeof ... ( Idx ) == DIM_, int>::type = 0>
    const T_ & operator () ( Idx ... idx ) const
    {
      size_t tmp[] = { static_cast<size_t> ( idx ) ... };
      return m_Data[flatIndex ( tmp )];
    }

    template <typename ... Args>
    decltype(auto) slice ( const Args & ... args )
    {
      if ( sizeof ... ( args ) > DIM_ )
        throw std::out_of_range ( "too many arguments" );

      std::vector<CSlice> slices;

      for ( size_t i = 0; i < DIM_; ++i )
        slices . push_back ( CSlice { 0, m_Dims[i], 1, false } );

      fillSlices ( slices, 0, args ... );

      size_t base = 0;
      std::vector<size_t> viewDims;
      std::vector<long long> viewStrides;

      for ( size_t i = 0; i < DIM_; ++i )
      {
        base += slices[i] . m_Start * m_Strides[i];

        if ( ! slices[i] . m_Fixed )
        {
          viewDims . push_back ( slices[i] . m_Size );
          viewStrides . push_back (
              static_cast<long long> ( slices[i] . m_Stride )
              * static_cast<long long> ( m_Strides[i] ) );
        }
      }

      if constexpr ( DIM_ - CCountFixed<Args...>::value == 0 )
        return ( m_Data[base] );
      else
        return CTensorView<T_, DIM_ - CCountFixed<Args...>::value>
               ( &m_Data, base, viewDims, viewStrides );
    }

    friend std::ostream & operator << ( std::ostream & os, const CTensor & x )
    {
      x . printRec ( os, 0, 0, 0 );
      return os;
    }

  private:
    std::vector<T_>      m_Data;
    std::vector<size_t>  m_Dims;
    std::vector<size_t>  m_Strides;

    void prepareStrides ()
    {
      m_Strides . assign ( DIM_, 1 );

      if ( DIM_ == 0 )
        return;

      for ( size_t i = DIM_ - 1; i > 0; --i )
        m_Strides[i - 1] = m_Strides[i] * m_Dims[i];
    }

    size_t flatIndex ( const size_t idx[] ) const
    {
      size_t res = 0;

      for ( size_t i = 0; i < DIM_; ++i )
      {
        if ( idx[i] >= m_Dims[i] )
          throw std::out_of_range ( "index out of range" );

        res += idx[i] * m_Strides[i];
      }

      return res;
    }

    void setSlice ( std::vector<CSlice> & slices, size_t pos, const CRange & r )
    {
      if ( pos >= DIM_ || r . m_To >= m_Dims[pos] )
        throw std::out_of_range ( "range out of range" );

      slices[pos] = CSlice { r . m_From, r . m_To - r . m_From + 1, 1, false };
    }

    void setSlice ( std::vector<CSlice> & slices, size_t pos, const CRangeRev & r )
    {
      if ( pos >= DIM_ || r . m_From >= m_Dims[pos] )
        throw std::out_of_range ( "range out of range" );

      slices[pos] = CSlice { r . m_From, r . m_From - r . m_To + 1, -1, false };
    }

    template <typename X_>
    typename std::enable_if<std::is_integral<X_>::value, void>::type
    setSlice ( std::vector<CSlice> & slices, size_t pos, X_ idx )
    {
      size_t x = static_cast<size_t> ( idx );

      if ( pos >= DIM_ || x >= m_Dims[pos] )
        throw std::out_of_range ( "index out of range" );

      slices[pos] = CSlice { x, 1, 1, true };
    }

    void fillSlices ( std::vector<CSlice> &, size_t )
    {
    }

    template <typename First, typename ... Rest>
    void fillSlices ( std::vector<CSlice> & slices,
                      size_t pos,
                      const First & first,
                      const Rest & ... rest )
    {
      setSlice ( slices, pos, first );
      fillSlices ( slices, pos + 1, rest ... );
    }

    void printSpaces ( std::ostream & os, size_t cnt ) const
    {
      for ( size_t i = 0; i < cnt; ++i )
        os << " ";
    }

    void printRec ( std::ostream & os, size_t dim, long long offset, size_t indent ) const
    {
      if ( dim + 1 == DIM_ )
      {
        os << "{";

        for ( size_t i = 0; i < m_Dims[dim]; ++i )
        {
          if ( i )
            os << ", ";

          os << m_Data[static_cast<size_t> (
              offset + static_cast<long long> ( i * m_Strides[dim] ) )];
        }

        os << "}";
        return;
      }

      os << "{\n";

      for ( size_t i = 0; i < m_Dims[dim]; ++i )
      {
        printSpaces ( os, indent + 2 );

        printRec (
            os,
            dim + 1,
            offset + static_cast<long long> ( i * m_Strides[dim] ),
            indent + 2 );

        if ( i + 1 != m_Dims[dim] )
          os << ",";

        os << "\n";
      }

      printSpaces ( os, indent );
      os << "}";
    }
};

template <typename T_, size_t DIM_>
class CTensorView
{
  public:
    CTensorView ()
      : m_Data ( nullptr ), m_Base ( 0 )
    {
    }

    CTensorView ( std::vector<T_> * data,
                  size_t base,
                  const std::vector<size_t> & dims,
                  const std::vector<long long> & strides )
      : m_Data ( data ),
        m_Base ( base ),
        m_Dims ( dims ),
        m_Strides ( strides )
    {
    }

    template <typename ... Idx,
              typename std::enable_if<sizeof ... ( Idx ) == DIM_, int>::type = 0>
    T_ & operator () ( Idx ... idx )
    {
      size_t tmp[] = { static_cast<size_t> ( idx ) ... };
      return ( *m_Data )[flatIndex ( tmp )];
    }

    template <typename ... Idx,
              typename std::enable_if<sizeof ... ( Idx ) == DIM_, int>::type = 0>
    const T_ & operator () ( Idx ... idx ) const
    {
      size_t tmp[] = { static_cast<size_t> ( idx ) ... };
      return ( *m_Data )[flatIndex ( tmp )];
    }

    friend std::ostream & operator << ( std::ostream & os, const CTensorView & x )
    {
      x . printRec ( os, 0, static_cast<long long> ( x . m_Base ), 0 );
      return os;
    }

  private:
    std::vector<T_> *       m_Data;
    size_t                  m_Base;
    std::vector<size_t>     m_Dims;
    std::vector<long long>  m_Strides;

    size_t flatIndex ( const size_t idx[] ) const
    {
      long long res = static_cast<long long> ( m_Base );

      for ( size_t i = 0; i < DIM_; ++i )
      {
        if ( idx[i] >= m_Dims[i] )
          throw std::out_of_range ( "index out of range" );

        res += static_cast<long long> ( idx[i] ) * m_Strides[i];
      }

      return static_cast<size_t> ( res );
    }

    void printSpaces ( std::ostream & os, size_t cnt ) const
    {
      for ( size_t i = 0; i < cnt; ++i )
        os << " ";
    }

    void printRec ( std::ostream & os, size_t dim, long long offset, size_t indent ) const
    {
      if ( dim + 1 == DIM_ )
      {
        os << "{";

        for ( size_t i = 0; i < m_Dims[dim]; ++i )
        {
          if ( i )
            os << ", ";

          os << ( *m_Data )[static_cast<size_t> (
              offset + static_cast<long long> ( i ) * m_Strides[dim] )];
        }

        os << "}";
        return;
      }

      os << "{\n";

      for ( size_t i = 0; i < m_Dims[dim]; ++i )
      {
        printSpaces ( os, indent + 2 );

        printRec (
            os,
            dim + 1,
            offset + static_cast<long long> ( i ) * m_Strides[dim],
            indent + 2 );

        if ( i + 1 != m_Dims[dim] )
          os << ",";

        os << "\n";
      }

      printSpaces ( os, indent );
      os << "}";
    }
};

#ifndef __PROGTEST__
template <typename T_>
std::string  toString ( const T_ & x )
{
  std::ostringstream oss;
  oss << x;
  return oss . str ();
}

template <typename T_>
int maxParamCount ( T_  & v )
{
  if constexpr ( requires { v ( 0, 0, 0, 0, 0, 0, 0 ); } )
    return 7;
  if constexpr ( requires { v ( 0, 0, 0, 0, 0, 0 ); } )
    return 6;
  if constexpr ( requires { v ( 0, 0, 0, 0, 0 ); } )
    return 5;
  if constexpr ( requires { v ( 0, 0, 0, 0 ); } )
    return 4;
  if constexpr ( requires { v ( 0, 0, 0 ); } )
    return 3;
  if constexpr ( requires { v ( 0, 0 ); } )
    return 2;
  if constexpr ( requires { v ( 0 ); } )
    return 1;
  if constexpr ( requires { v (); } )
    return 0;
  return -1;
}

template <typename T_>
int minParamCount ( T_  & v )
{
  if constexpr ( requires { v (); } )
    return 0;
  if constexpr ( requires { v ( 0 ); } )
    return 1;
  if constexpr ( requires { v ( 0, 0 ); } )
    return 2;
  if constexpr ( requires { v ( 0, 0, 0 ); } )
    return 3;
  if constexpr ( requires { v ( 0, 0, 0, 0 ); } )
    return 4;
  if constexpr ( requires { v ( 0, 0, 0, 0, 0 ); } )
    return 5;
  if constexpr ( requires { v ( 0, 0, 0, 0, 0, 0 ); } )
    return 6;
  if constexpr ( requires { v ( 0, 0, 0, 0, 0, 0, 0 ); } )
    return 7;
  return -1;
}

template <typename T_>
int paramCount ( T_ & v )
{
  int min = minParamCount ( v );
  int max = maxParamCount ( v );
  return min == max ? min : -1;
}

int main ()
{
  CTensor<int,2> m1 ( 0, 3, 5 );
  CTensor<int,2> m2 { { 1, 2, 3 }, { 4, 5, 6 } };
  CTensor<int,3> m3
  {
    {
       { 10, 11, 12, 13, 14 },
       { 15, 16, 17, 18, 19 },
       { 20, 21, 22, 23, 24 },
       { 25, 26, 27, 28, 29 },
    },
    {
       { 31, 32, 33, 34, 35 },
       { 36, 37, 38, 39, 40 },
       { 41, 42, 43, 44, 45 },
       { 46, 47, 48, 49, 50 },
    },
    {
       { 60, 61, 62, 63, 64 },
       { 65, 66, 67, 68, 69 },
       { 70, 71, 72, 73, 74 },
       { 75, 76, 77, 78, 79 },
    }
  };
  CTensor<std::string,2> m4
  {
    { "test", "progtest" },
    { "PA1", "PA2" }
  };
  CTensor<int,5> m5 ( 0, 2, 3, 4, 5, 6 );

  assert ( toString ( m1 ) == R"({
  {0, 0, 0, 0, 0},
  {0, 0, 0, 0, 0},
  {0, 0, 0, 0, 0}
})" );

  assert ( toString ( m2 ) == R"({
  {1, 2, 3},
  {4, 5, 6}
})" );

  assert ( toString ( m3 ) == R"({
  {
    {10, 11, 12, 13, 14},
    {15, 16, 17, 18, 19},
    {20, 21, 22, 23, 24},
    {25, 26, 27, 28, 29}
  },
  {
    {31, 32, 33, 34, 35},
    {36, 37, 38, 39, 40},
    {41, 42, 43, 44, 45},
    {46, 47, 48, 49, 50}
  },
  {
    {60, 61, 62, 63, 64},
    {65, 66, 67, 68, 69},
    {70, 71, 72, 73, 74},
    {75, 76, 77, 78, 79}
  }
})" );

  assert ( toString ( m4 ) == R"({
  {test, progtest},
  {PA1, PA2}
})" );

  assert ( toString ( m2 . slice ( CRange ( 0, 1 ), CRange ( 1, 2 ) ) ) == R"({
  {2, 3},
  {5, 6}
})" );
  assert ( toString ( m2 . slice ( 0, CRange ( 1, 2 ) ) ) == "{2, 3}" );
  assert ( toString ( m2 . slice ( 1 ) ) == "{4, 5, 6}" );
  assert ( toString ( m2 . slice ( CRange ( 0, 1 ), 2 ) ) == "{3, 6}" );

  CTensorView<int,3> v3 = m3 . slice ( CRange ( 1, 2 ), CRange ( 0, 2 ), CRange ( 0, 3 ) );
  assert ( toString ( v3 ) == R"({
  {
    {31, 32, 33, 34},
    {36, 37, 38, 39},
    {41, 42, 43, 44}
  },
  {
    {60, 61, 62, 63},
    {65, 66, 67, 68},
    {70, 71, 72, 73}
  }
})" );

  CTensorView<int,2> v2 = m3 . slice ( 1, CRange ( 0, 2 ), CRange ( 0, 3 ) );
  assert ( toString ( v2 ) == R"({
  {31, 32, 33, 34},
  {36, 37, 38, 39},
  {41, 42, 43, 44}
})" );


  v2 = m3 . slice ( CRange ( 1, 2 ), 2, CRange ( 0, 3 ) );
  assert ( toString ( v2 ) == R"({
  {41, 42, 43, 44},
  {70, 71, 72, 73}
})" );

  v2 = m3 . slice ( CRange ( 1, 2 ), CRange ( 0, 2 ), 3 );
  assert ( toString ( v2 ) == R"({
  {34, 39, 44},
  {63, 68, 73}
})" );


  v2 = m3 . slice ( CRangeRev ( 2, 0 ), 1, CRange ( 4, 4 ) );
  assert ( toString ( v2 ) == R"({
  {69},
  {40},
  {19}
})" );

  v2 = m3 . slice ( CRangeRev ( 2, 0 ), 2 );
  assert ( toString ( v2 ) == R"({
  {70, 71, 72, 73, 74},
  {41, 42, 43, 44, 45},
  {20, 21, 22, 23, 24}
})" );

  assert ( v2 ( 1, 1 ) == 42 );
  v2 ( 1, 1 ) = 666;
  assert ( v2 ( 1, 1 ) == 666 );
  assert ( toString ( v2 ) == R"({
  {70, 71, 72, 73, 74},
  {41, 666, 43, 44, 45},
  {20, 21, 22, 23, 24}
})" );

  assert ( toString ( m3 ) == R"({
  {
    {10, 11, 12, 13, 14},
    {15, 16, 17, 18, 19},
    {20, 21, 22, 23, 24},
    {25, 26, 27, 28, 29}
  },
  {
    {31, 32, 33, 34, 35},
    {36, 37, 38, 39, 40},
    {41, 666, 43, 44, 45},
    {46, 47, 48, 49, 50}
  },
  {
    {60, 61, 62, 63, 64},
    {65, 66, 67, 68, 69},
    {70, 71, 72, 73, 74},
    {75, 76, 77, 78, 79}
  }
})" );

  CTensorView<int,1> v1 = m3 . slice ( 1, 2, CRange ( 1, 2 ) );
  assert ( toString ( v1 ) == "{666, 43}" );

  v1 = m3 . slice ( 1, 2, CRange ( 1, 1 ) );
  assert ( toString ( v1 ) == "{666}" );

  v1 = m3 . slice ( CRange ( 0, 2 ), 2, 3 );
  assert ( toString ( v1 ) == "{23, 44, 73}" );

  assert ( (std::is_same_v<std::decay_t<decltype ( m3 . slice ( 1, 2, 1 ) )>, int>)
           && m3 . slice ( 1, 2, 1 ) == 666 );

  v1 = m5 . slice ( 0, 1, 2, 3 );
  assert ( toString ( v1 ) == "{0, 0, 0, 0, 0, 0}" );

  assert ( toString ( m4 . slice ( CRangeRev ( 1, 0 ), CRangeRev ( 1, 0 ) ) ) == R"({
  {PA2, PA1},
  {progtest, test}
})" );

  try
  {
    m3 ( 2, 3, 5 ) ++;
    assert ( "missing an exception" == nullptr );
  }
  catch ( const std::exception & e )
  {
  }

  try
  {
    v2 ( 2, 5 ) --;
    assert ( "missing an exception" == nullptr );
  }
  catch ( const std::exception & e )
  {
  }

  try
  {
    CTensor<int, 2> m5
    {
      { 3, 5, 8 },
      { 2, 7 }
    };
    assert ( "missing an exception" == nullptr );
  }
  catch ( const std::exception & e )
  {
  }

  try
  {
    m1 . slice ( CRange ( 0, 4 ), CRange ( 0, 2 ) );
    assert ( "missing an exception" == nullptr );
  }
  catch ( const std::exception & e )
  {
  }

  assert ( paramCount ( m1 ) == 2 );
  assert ( paramCount ( m2 ) == 2 );
  assert ( paramCount ( m3 ) == 3 );
  assert ( paramCount ( m4 ) == 2 );
  assert ( paramCount ( m5 ) == 5 );

  assert ( paramCount ( v3 ) == 3 );
  assert ( paramCount ( v2 ) == 2 );
  assert ( paramCount ( v1 ) == 1 );

  return EXIT_SUCCESS;
}
#endif /* __PROGTEST__ */
