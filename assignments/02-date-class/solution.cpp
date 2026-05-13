#ifndef __PROGTEST__
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <cassert>
#include <iostream>
#include <iomanip>
#include <string>
#include <sstream>
#include <stdexcept>
#include <compare>
#endif /* __PROGTEST__ */

//=================================================================================================
std::ios_base & ( * date_format ( const char * fmt ) ) ( std::ios_base & x )
{
  return [] ( std::ios_base & ios ) -> std::ios_base & { return ios; };
}
//=================================================================================================

bool isLeapYear(int year) {
    if (year % 4000 == 0) return false;
    if (year % 400 == 0) return true;
    if (year % 100 == 0) return false;
    if (year % 4 == 0) return true;
    return false;
}

int getDaysInMonth(int year, int month) {
    int days[] = {0, 31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year))
        return 29;
    return days[month];
}

bool isValidDate(int year, int month, int day) {
    if (year < 2000) return false;
    if (month < 1 || month > 12) return false;
    if (day < 1) return false;
    if (day > getDaysInMonth(year, month)) return false;
    return true;
}

int dateToDays(int year, int month, int day) {
    int totalDays = 0;

    for (int y = 2000; y < year; y++) {
        if (isLeapYear(y))
            totalDays += 366;
        else
            totalDays += 365;
    }

    for (int m = 1; m < month; m++) {
        totalDays += getDaysInMonth(year, m);
    }

    // 2000-01-01 is used as day 0
    totalDays += (day - 1);
    return totalDays;
}

class InvalidDateException {
};

class CDate;
CDate daysToDate(int dayNumber);

class CDate
{
  private:
    int m_Year;
    int m_Month;
    int m_Day;

  public:
    CDate(int year, int month, int day) {
        if (!isValidDate(year, month, day))
            throw InvalidDateException();

        m_Year = year;
        m_Month = month;
        m_Day = day;
    }

    int toDays() const {
        return dateToDays(m_Year, m_Month, m_Day);
    }

    CDate operator + (int days) const {
        return daysToDate(toDays() + days);
    }

    CDate operator - (int days) const {
        return daysToDate(toDays() - days);
    }

    int operator - (const CDate & other) const {
        return toDays() - other.toDays();
    }

    bool operator == (const CDate & other) const {
        return toDays() == other.toDays();
    }

    bool operator != (const CDate & other) const {
        return toDays() != other.toDays();
    }

    bool operator < (const CDate & other) const {
        return toDays() < other.toDays();
    }

    bool operator <= (const CDate & other) const {
        return toDays() <= other.toDays();
    }

    bool operator > (const CDate & other) const {
        return toDays() > other.toDays();
    }

    bool operator >= (const CDate & other) const {
        return toDays() >= other.toDays();
    }

    CDate & operator ++ () {
    *this = *this + 1;
    return *this;
    }

    CDate & operator -- () {
    *this = *this - 1;
    return *this;
    }

    CDate operator ++ (int) {
    CDate oldDate = *this;
    *this = *this + 1;
    return oldDate;
    }

    CDate operator -- (int) {
    CDate oldDate = *this;
    *this = *this - 1;
    return oldDate;
    }

    friend std::ostream& operator << (std::ostream& os, const CDate & date);
    friend std::istream & operator >> (std::istream & is, CDate & date);
};

std::ostream & operator << (std::ostream & os, const CDate & date) {
    std::ostringstream tmp;

    tmp << date.m_Year << "-";

    if (date.m_Month < 10)
        tmp << '0';
    tmp << date.m_Month << "-";

    if (date.m_Day < 10)
        tmp << '0';
    tmp << date.m_Day;

    os << tmp.str();
    return os;
}

std::istream & operator >> (std::istream & is, CDate & date) {
    // Read into temporary variables first so the original object
    // remains unchanged if the input is invalid.
    is >> std::ws;

    char yearText[5];
    char monthText[3];
    char dayText[3];
    char dash1, dash2;

    if (!is.read(yearText, 4))
        return is;
    yearText[4] = '\0';

    if (!is.get(dash1))
        return is;

    if (!is.read(monthText, 2))
        return is;
    monthText[2] = '\0';

    if (!is.get(dash2))
        return is;

    if (!is.read(dayText, 2))
        return is;
    dayText[2] = '\0';

    for (int i = 0; i < 4; i++) {
        if (yearText[i] < '0' || yearText[i] > '9') {
            is.setstate(std::ios::failbit);
            return is;
        }
    }

    for (int i = 0; i < 2; i++) {
        if (monthText[i] < '0' || monthText[i] > '9') {
            is.setstate(std::ios::failbit);
            return is;
        }
    }

    for (int i = 0; i < 2; i++) {
        if (dayText[i] < '0' || dayText[i] > '9') {
            is.setstate(std::ios::failbit);
            return is;
        }
    }

    if (dash1 != '-' || dash2 != '-') {
        is.setstate(std::ios::failbit);
        return is;
    }

    int year = (yearText[0] - '0') * 1000
             + (yearText[1] - '0') * 100
             + (yearText[2] - '0') * 10
             + (yearText[3] - '0');

    int month = (monthText[0] - '0') * 10
              + (monthText[1] - '0');

    int day = (dayText[0] - '0') * 10
            + (dayText[1] - '0');

    if (!isValidDate(year, month, day)) {
        is.setstate(std::ios::failbit);
        return is;
    }

    date = CDate(year, month, day);
    return is;
}

CDate daysToDate(int dayNumber) {
    if (dayNumber < 0)
        throw InvalidDateException();

    int year = 2000;
    int month = 1;
    int remainingDays = dayNumber;

    // Find the correct year
    while (true) {
        int daysInCurrentYear;

        if (isLeapYear(year))
            daysInCurrentYear = 366;
        else
            daysInCurrentYear = 365;

        if (remainingDays >= daysInCurrentYear) {
            remainingDays -= daysInCurrentYear;
            year++;
        } else {
            break;
        }
    }

    // Find the correct month
    while (true) {
        int daysInCurrentMonth = getDaysInMonth(year, month);

        if (remainingDays >= daysInCurrentMonth) {
            remainingDays -= daysInCurrentMonth;
            month++;
        } else {
            break;
        }
    }

    int day = remainingDays + 1;
    return CDate(year, month, day);
}

#ifndef __PROGTEST__
int main ()
{
  std::ostringstream oss;
  std::istringstream iss;

  CDate a ( 2000, 1, 2 );
  CDate b ( 2010, 2, 3 );
  CDate c ( 2004, 2, 10 );
  oss . str ("");
  oss << a;
  assert ( oss . str () == "2000-01-02" );
  oss . str ("");
  oss << b;
  assert ( oss . str () == "2010-02-03" );
  oss . str ("");
  oss << c;
  assert ( oss . str () == "2004-02-10" );
  a = a + 1500;
  oss . str ("");
  oss << a;
  assert ( oss . str () == "2004-02-10" );
  b = b - 2000;
  oss . str ("");
  oss << b;
  assert ( oss . str () == "2004-08-13" );
  assert ( b - a == 185 );
  assert ( ( b == a ) == false );
  assert ( ( b != a ) == true );
  assert ( ( b <= a ) == false );
  assert ( ( b < a ) == false );
  assert ( ( b >= a ) == true );
  assert ( ( b > a ) == true );
  assert ( ( c == a ) == true );
  assert ( ( c != a ) == false );
  assert ( ( c <= a ) == true );
  assert ( ( c < a ) == false );
  assert ( ( c >= a ) == true );
  assert ( ( c > a ) == false );
  a = ++c;
  oss . str ( "" );
  oss << a << " " << c;
  assert ( oss . str () == "2004-02-11 2004-02-11" );
  a = --c;
  oss . str ( "" );
  oss << a << " " << c;
  assert ( oss . str () == "2004-02-10 2004-02-10" );
  a = c++;
  oss . str ( "" );
  oss << a << " " << c;
  assert ( oss . str () == "2004-02-10 2004-02-11" );
  a = c--;
  oss . str ( "" );
  oss << a << " " << c;
  assert ( oss . str () == "2004-02-11 2004-02-10" );
  iss . clear ();
  iss . str ( "2015-09-03" );
  assert ( ( iss >> a ) );
  oss . str ("");
  oss << a;
  assert ( oss . str () == "2015-09-03" );
  a = a + 70;
  oss . str ("");
  oss << a;
  assert ( oss . str () == "2015-11-12" );
  oss . str ("");
  oss << std::setw ( 20 ) << a;
  assert ( oss . str () == "          2015-11-12" );

  CDate d ( 2000, 1, 1 );
  try
  {
    CDate e ( 2000, 32, 1 );
    assert ( "No exception thrown!" == nullptr );
  }
  catch ( ... )
  {
  }
  iss . clear ();
  iss . str ( "2000-12-33" );
  assert ( ! ( iss >> d ) );
  oss . str ("");
  oss << d;
  assert ( oss . str () == "2000-01-01" );
  iss . clear ();
  iss . str ( "2000-11-31" );
  assert ( ! ( iss >> d ) );
  oss . str ("");
  oss << d;
  assert ( oss . str () == "2000-01-01" );
  iss . clear ();
  iss . str ( "2000-02-29" );
  assert ( ( iss >> d ) );
  oss . str ("");
  oss << d;
  assert ( oss . str () == "2000-02-29" );
  iss . clear ();
  iss . str ( "2001-02-29" );
  assert ( ! ( iss >> d ) );
  oss . str ("");
  oss << d;
  assert ( oss . str () == "2000-02-29" );

  //-----------------------------------------------------------------------------
  // bonus test examples
  //-----------------------------------------------------------------------------
  CDate f ( 2000, 5, 12 );
  oss . str ("");
  oss << f;
  assert ( oss . str () == "2000-05-12" );
  oss . str ("");
  oss << date_format ( "%Y/%m/%d" ) << f;
  assert ( oss . str () == "2000/05/12" );
  oss . str ("");
  oss << date_format ( "%d.%m.%Y" ) << f;
  assert ( oss . str () == "12.05.2000" );
  oss . str ("");
  oss << date_format ( "%m/%d/%Y" ) << f;
  assert ( oss . str () == "05/12/2000" );
  oss . str ("");
  oss << date_format ( "%Y%m%d" ) << f;
  assert ( oss . str () == "20000512" );
  oss . str ("");
  oss << date_format ( "hello kitty" ) << f;
  assert ( oss . str () == "hello kitty" );
  oss . str ("");
  oss << date_format ( "%d%d%d%d%d%d%m%m%m%Y%Y%Y%%%%%%%%%%" ) << f;
  assert ( oss . str () == "121212121212050505200020002000%%%%%" );
  oss . str ("");
  oss << date_format ( "%Y-%m-%d" ) << f;
  assert ( oss . str () == "2000-05-12" );
  iss . clear ();
  iss . str ( "2001-01-1" );
  assert ( ! ( iss >> f ) );
  oss . str ("");
  oss << f;
  assert ( oss . str () == "2000-05-12" );
  iss . clear ();
  iss . str ( "2001-1-01" );
  assert ( ! ( iss >> f ) );
  oss . str ("");
  oss << f;
  assert ( oss . str () == "2000-05-12" );
  iss . clear ();
  iss . str ( "2001-001-01" );
  assert ( ! ( iss >> f ) );
  oss . str ("");
  oss << f;
  assert ( oss . str () == "2000-05-12" );
  iss . clear ();
  iss . str ( "2001-01-02" );
  assert ( ( iss >> date_format ( "%Y-%m-%d" ) >> f ) );
  oss . str ("");
  oss << f;
  assert ( oss . str () == "2001-01-02" );
  iss . clear ();
  iss . str ( "05.06.2003" );
  assert ( ( iss >> date_format ( "%d.%m.%Y" ) >> f ) );
  oss . str ("");
  oss << f;
  assert ( oss . str () == "2003-06-05" );
  iss . clear ();
  iss . str ( "07/08/2004" );
  assert ( ( iss >> date_format ( "%m/%d/%Y" ) >> f ) );
  oss . str ("");
  oss << f;
  assert ( oss . str () == "2004-07-08" );
  iss . clear ();
  iss . str ( "2002*03*04" );
  assert ( ( iss >> date_format ( "%Y*%m*%d" ) >> f ) );
  oss . str ("");
  oss << f;
  assert ( oss . str () == "2002-03-04" );
  iss . clear ();
  iss . str ( "C++09format10PA22006rulez" );
  assert ( ( iss >> date_format ( "C++%mformat%dPA2%Yrulez" ) >> f ) );
  oss . str ("");
  oss << f;
  assert ( oss . str () == "2006-09-10" );
  iss . clear ();
  iss . str ( "%12%13%2010%" );
  assert ( ( iss >> date_format ( "%%%m%%%d%%%Y%%" ) >> f ) );
  oss . str ("");
  oss << f;
  assert ( oss . str () == "2010-12-13" );

  CDate g ( 2000, 6, 8 );
  iss . clear ();
  iss . str ( "2001-11-33" );
  assert ( ! ( iss >> date_format ( "%Y-%m-%d" ) >> g ) );
  oss . str ("");
  oss << g;
  assert ( oss . str () == "2000-06-08" );
  iss . clear ();
  iss . str ( "29.02.2003" );
  assert ( ! ( iss >> date_format ( "%d.%m.%Y" ) >> g ) );
  oss . str ("");
  oss << g;
  assert ( oss . str () == "2000-06-08" );
  iss . clear ();
  iss . str ( "14/02/2004" );
  assert ( ! ( iss >> date_format ( "%m/%d/%Y" ) >> g ) );
  oss . str ("");
  oss << g;
  assert ( oss . str () == "2000-06-08" );
  iss . clear ();
  iss . str ( "2002-03" );
  assert ( ! ( iss >> date_format ( "%Y-%m" ) >> g ) );
  oss . str ("");
  oss << g;
  assert ( oss . str () == "2000-06-08" );
  iss . clear ();
  iss . str ( "hello kitty" );
  assert ( ! ( iss >> date_format ( "hello kitty" ) >> g ) );
  oss . str ("");
  oss << g;
  assert ( oss . str () == "2000-06-08" );
  iss . clear ();
  iss . str ( "2005-07-12-07" );
  assert ( ! ( iss >> date_format ( "%Y-%m-%d-%m" ) >> g ) );
  oss . str ("");
  oss << g;
  assert ( oss . str () == "2000-06-08" );
  iss . clear ();
  iss . str ( "20000101" );
  assert ( ( iss >> date_format ( "%Y%m%d" ) >> g ) );
  oss . str ("");
  oss << g;
  assert ( oss . str () == "2000-01-01" );

  return EXIT_SUCCESS;
}
#endif /* __PROGTEST__ */   