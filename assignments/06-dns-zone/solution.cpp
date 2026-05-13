#ifndef __PROGTEST__
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <cctype>
#include <cmath>
#include <cassert>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <string>
#include <vector>
#include <list>
#include <map>
#include <set>
#include <unordered_map>
#include <unordered_set>
#include <algorithm>
#include <memory>
#include <functional>
#include <stdexcept>
#include "ipaddress.h"
using namespace std::literals;
#endif /* __PROGTEST__ */

// Common abstract base class for all DNS records.
// It stores the shared record name and defines the polymorphic interface.
class CRecords
{
  public:
    explicit CRecords ( const std::string & name )
      : m_Name ( name )
    {
    }

    virtual ~CRecords () = default;

    const std::string & name () const
    {
      return m_Name;
    }

    virtual std::string type   () const = 0;
    virtual void        print  ( std::ostream & os ) const = 0;
    virtual CRecords  * clone  () const = 0;

    // The actual comparison is implemented in derived classes.
    virtual bool        equals ( const CRecords & other ) const = 0;

  private:
    std::string m_Name;
};

std::ostream & operator << ( std::ostream & os, const CRecords & rec )
{
  rec . print ( os );
  return os;
}

class CRecA : public CRecords
{
  public:
    CRecA ( const std::string & name, const CIPv4 & addr )
      : CRecords ( name ), m_Addr ( addr )
    {
    }

    std::string type () const override
    {
      return "A";
    }

    void print ( std::ostream & os ) const override
    {
      os << name () << ' ' << type () << ' ' << m_Addr;
    }

    CRecords * clone () const override
    {
      return new CRecA ( *this );
    }

    bool equals ( const CRecords & other ) const override
    {
      const CRecA * x = dynamic_cast<const CRecA *> ( &other );

      return x != nullptr
          && name () == x -> name ()
          && m_Addr == x -> m_Addr;
    }

  private:
    CIPv4 m_Addr;
};

class CRecAAAA : public CRecords
{
  public:
    CRecAAAA ( const std::string & name, const CIPv6 & addr )
      : CRecords ( name ), m_Addr ( addr )
    {
    }

    std::string type () const override
    {
      return "AAAA";
    }

    void print ( std::ostream & os ) const override
    {
      os << name () << ' ' << type () << ' ' << m_Addr;
    }

    CRecords * clone () const override
    {
      return new CRecAAAA ( *this );
    }

    bool equals ( const CRecords & other ) const override
    {
      const CRecAAAA * x = dynamic_cast<const CRecAAAA *> ( &other );

      return x != nullptr
          && name () == x -> name ()
          && m_Addr == x -> m_Addr;
    }

  private:
    CIPv6 m_Addr;
};

class CRecMX : public CRecords
{
  public:
    CRecMX ( const std::string & name, const std::string & server, int priority )
      : CRecords ( name ), m_Priority ( priority ), m_Server ( server )
    {
    }

    std::string type () const override
    {
      return "MX";
    }

    void print ( std::ostream & os ) const override
    {
      os << name () << ' ' << type () << ' ' << m_Priority << ' ' << m_Server;
    }

    CRecords * clone () const override
    {
      return new CRecMX ( *this );
    }

    bool equals ( const CRecords & other ) const override
    {
      const CRecMX * x = dynamic_cast<const CRecMX *> ( &other );

      return x != nullptr
          && name () == x -> name ()
          && m_Priority == x -> m_Priority
          && m_Server == x -> m_Server;
    }

  private:
    int         m_Priority;
    std::string m_Server;
};

// Read-only search result returned by CZone::search.
// It references records owned by the zone and provides size(), operator[],
// and formatted output required by the testing interface.
class CSearchResult
{
  public:
    size_t size () const
    {
      return m_Records . size ();
    }

    // Returns the selected record as a reference.
    // Throws std::out_of_range if the index is invalid.
    const CRecords & operator [] ( size_t index ) const
    {
      if ( index >= m_Records . size () )
        throw std::out_of_range ( "search result index" );

      return *m_Records[index];
    }

    void add ( const CRecords * rec )
    {
      m_Records . push_back ( rec );
    }

    friend std::ostream & operator << ( std::ostream & os, const CSearchResult & result )
    {
      for ( const auto & rec : result . m_Records )
        os << *rec << '\n';

      return os;
    }

  private:
    std::vector<const CRecords *> m_Records;
};

class CZone
{
  public:
    explicit CZone ( const std::string & zoneName )
      : m_ZoneName ( zoneName )
    {
    }

    // Deep-copy constructor. Records are cloned to preserve polymorphic types.
    CZone ( const CZone & other )
      : m_ZoneName ( other . m_ZoneName )
    {
      cloneRecords ( other . m_Records );
    }

    // Deep-copy assignment operator.
    // Existing records are removed before cloning records from the source zone.
    CZone & operator = ( const CZone & other )
    {
      if ( this == &other )
        return *this;

      m_ZoneName = other . m_ZoneName;
      m_Records . clear ();
      cloneRecords ( other . m_Records );

      return *this;
    }

    bool add ( const CRecords & rec )
    {
      for ( const auto & existing : m_Records )
        if ( existing -> equals ( rec ) )
          return false;

      m_Records . push_back ( std::unique_ptr<CRecords> ( rec . clone () ) );
      return true;
    }

    bool del ( const CRecords & rec )
    {
      for ( auto it = m_Records . begin (); it != m_Records . end (); ++it )
      {
        if ( ( *it ) -> equals ( rec ) )
        {
          m_Records . erase ( it );
          return true;
        }
      }

      return false;
    }

    // Searches all records with the given name and returns a read-only result object.
    // The result does not own the records - it only stores pointers to records owned by the zone.
    CSearchResult search ( const std::string & name ) const
    {
      CSearchResult result;

      for ( const auto & rec : m_Records )
        if ( rec -> name () == name )
          result . add ( rec . get () );

      return result;
    }

    friend std::ostream & operator << ( std::ostream & os, const CZone & zone )
    {
      os << zone . m_ZoneName << '\n';

      for ( size_t i = 0; i < zone . m_Records . size (); ++i )
      {
        os << ( i + 1 == zone . m_Records . size () ? " \\- " : " +- " );
        os << *zone . m_Records[i] << '\n';
      }

      return os;
    }

  private:
    // Clones all records from another zone into this zone.
    // Used to implement deep copying while preserving polymorphic record types.
    void cloneRecords ( const std::vector<std::unique_ptr<CRecords>> & src )
    {
      for ( const auto & rec : src )
        m_Records . push_back ( std::unique_ptr<CRecords> ( rec -> clone () ) );
    }

    std::string m_ZoneName;
    std::vector<std::unique_ptr<CRecords>> m_Records;
};

#ifndef __PROGTEST__
int main ()
{
  std::ostringstream oss;

  CZone z0 ( "fit.cvut.cz" );
  assert ( z0 . add ( CRecA ( "progtest", CIPv4 ( "147.32.232.142" ) ) ) == true );
  assert ( z0 . add ( CRecAAAA ( "progtest", CIPv6 ( "2001:718:2:2902:0:1:2:3" ) ) ) == true );
  assert ( z0 . add ( CRecA ( "courses", CIPv4 ( "147.32.232.158" ) ) ) == true );
  assert ( z0 . add ( CRecA ( "courses", CIPv4 ( "147.32.232.160" ) ) ) == true );
  assert ( z0 . add ( CRecA ( "courses", CIPv4 ( "147.32.232.159" ) ) ) == true );
  assert ( z0 . add ( CRecAAAA ( "progtest", CIPv6 ( "2001:718:2:2902:1:2:3:4" ) ) ) == true );
  assert ( z0 . add ( CRecMX ( "courses", "relay.fit.cvut.cz.", 0 ) ) == true );
  assert ( z0 . add ( CRecMX ( "courses", "relay2.fit.cvut.cz.", 10 ) ) == true );
  oss . str ( "" );
  oss << z0;
  assert ( oss . str () == 
    "fit.cvut.cz\n"
    " +- progtest A 147.32.232.142\n"
    " +- progtest AAAA 2001:718:2:2902:0:1:2:3\n"
    " +- courses A 147.32.232.158\n"
    " +- courses A 147.32.232.160\n"
    " +- courses A 147.32.232.159\n"
    " +- progtest AAAA 2001:718:2:2902:1:2:3:4\n"
    " +- courses MX 0 relay.fit.cvut.cz.\n"
    " \\- courses MX 10 relay2.fit.cvut.cz.\n" );
  assert ( z0 . search ( "progtest" ) . size () == 3 );
  oss . str ( "" );
  oss << z0 . search ( "progtest" );
  assert ( oss . str () == 
    "progtest A 147.32.232.142\n"
    "progtest AAAA 2001:718:2:2902:0:1:2:3\n"
    "progtest AAAA 2001:718:2:2902:1:2:3:4\n" );
  assert ( z0 . del ( CRecA ( "courses", CIPv4 ( "147.32.232.160" ) ) ) == true );
  assert ( z0 . add ( CRecA ( "courses", CIPv4 ( "147.32.232.122" ) ) ) == true );
  oss . str ( "" );
  oss << z0;
  assert ( oss . str () == 
    "fit.cvut.cz\n"
    " +- progtest A 147.32.232.142\n"
    " +- progtest AAAA 2001:718:2:2902:0:1:2:3\n"
    " +- courses A 147.32.232.158\n"
    " +- courses A 147.32.232.159\n"
    " +- progtest AAAA 2001:718:2:2902:1:2:3:4\n"
    " +- courses MX 0 relay.fit.cvut.cz.\n"
    " +- courses MX 10 relay2.fit.cvut.cz.\n"
    " \\- courses A 147.32.232.122\n" );
  assert ( z0 . search ( "courses" ) . size () == 5 );
  oss . str ( "" );
  oss << z0 . search ( "courses" );
  assert ( oss . str () == 
    "courses A 147.32.232.158\n"
    "courses A 147.32.232.159\n"
    "courses MX 0 relay.fit.cvut.cz.\n"
    "courses MX 10 relay2.fit.cvut.cz.\n"
    "courses A 147.32.232.122\n" );
  oss . str ( "" );
  oss << z0 . search ( "courses" ) [ 0 ];
  assert ( oss . str () == "courses A 147.32.232.158" );
  assert ( z0 . search ( "courses" ) [ 0 ] . name () == "courses" );
  assert ( z0 . search ( "courses" ) [ 0 ] . type () == "A" );
  oss . str ( "" );
  oss << z0 . search ( "courses" ) [ 1 ];
  assert ( oss . str () == "courses A 147.32.232.159" );
  assert ( z0 . search ( "courses" ) [ 1 ] . name () == "courses" );
  assert ( z0 . search ( "courses" ) [ 1 ] . type () == "A" );
  oss . str ( "" );
  oss << z0 . search ( "courses" ) [ 2 ];
  assert ( oss . str () == "courses MX 0 relay.fit.cvut.cz." );
  assert ( z0 . search ( "courses" ) [ 2 ] . name () == "courses" );
  assert ( z0 . search ( "courses" ) [ 2 ] . type () == "MX" );
  try
  {
    oss . str ( "" );
    oss << z0 . search ( "courses" ) [ 10 ];
    assert ( "No exception thrown!" == nullptr );
  }
  catch ( const std::out_of_range & e )
  {
  }
  catch ( ... )
  {
    assert ( "Invalid exception thrown!" == nullptr );
  }
  dynamic_cast<const CRecAAAA &> ( z0 . search ( "progtest" ) [ 1 ] );
  CZone z1 ( "fit2.cvut.cz" );
  z1 . add ( z0 . search ( "progtest" ) [ 2 ] );
  z1 . add ( z0 . search ( "progtest" ) [ 0 ] );
  z1 . add ( z0 . search ( "progtest" ) [ 1 ] );
  z1 . add ( z0 . search ( "courses" ) [ 2 ] );
  oss . str ( "" );
  oss << z1;
  assert ( oss . str () == 
    "fit2.cvut.cz\n"
    " +- progtest AAAA 2001:718:2:2902:1:2:3:4\n"
    " +- progtest A 147.32.232.142\n"
    " +- progtest AAAA 2001:718:2:2902:0:1:2:3\n"
    " \\- courses MX 0 relay.fit.cvut.cz.\n" );
  dynamic_cast<const CRecA &> ( z1 . search ( "progtest" ) [ 1 ] );

  CZone z2 ( "fit.cvut.cz" );
  assert ( z2 . add ( CRecA ( "progtest", CIPv4 ( "147.32.232.142" ) ) ) == true );
  assert ( z2 . add ( CRecAAAA ( "progtest", CIPv6 ( "2001:718:2:2902:0:1:2:3" ) ) ) == true );
  assert ( z2 . add ( CRecA ( "progtest", CIPv4 ( "147.32.232.144" ) ) ) == true );
  assert ( z2 . add ( CRecMX ( "progtest", "relay.fit.cvut.cz.", 10 ) ) == true );
  assert ( z2 . add ( CRecA ( "progtest", CIPv4 ( "147.32.232.142" ) ) ) == false );
  assert ( z2 . del ( CRecA ( "progtest", CIPv4 ( "147.32.232.140" ) ) ) == false );
  assert ( z2 . del ( CRecA ( "progtest", CIPv4 ( "147.32.232.142" ) ) ) == true );
  assert ( z2 . del ( CRecA ( "progtest", CIPv4 ( "147.32.232.142" ) ) ) == false );
  assert ( z2 . add ( CRecMX ( "progtest", "relay.fit.cvut.cz.", 20 ) ) == true );
  assert ( z2 . add ( CRecMX ( "progtest", "relay.fit.cvut.cz.", 10 ) ) == false );
  oss . str ( "" );
  oss << z2;
  assert ( oss . str () == 
    "fit.cvut.cz\n"
    " +- progtest AAAA 2001:718:2:2902:0:1:2:3\n"
    " +- progtest A 147.32.232.144\n"
    " +- progtest MX 10 relay.fit.cvut.cz.\n"
    " \\- progtest MX 20 relay.fit.cvut.cz.\n" );
  assert ( z2 . search ( "progtest" ) . size () == 4 );
  oss . str ( "" );
  oss << z2 . search ( "progtest" );
  assert ( oss . str () == 
    "progtest AAAA 2001:718:2:2902:0:1:2:3\n"
    "progtest A 147.32.232.144\n"
    "progtest MX 10 relay.fit.cvut.cz.\n"
    "progtest MX 20 relay.fit.cvut.cz.\n" );
  assert ( z2 . search ( "courses" ) . size () == 0 );
  oss . str ( "" );
  oss << z2 . search ( "courses" );
  assert ( oss . str () == "" );
  try
  {
    dynamic_cast<const CRecMX &> ( z2 . search ( "progtest" ) [ 0 ] );
    assert ( "Invalid type" == nullptr );
  }
  catch ( const std::bad_cast & e )
  {
  }

  CZone z4 ( "fit.cvut.cz" );
  assert ( z4 . add ( CRecA ( "progtest", CIPv4 ( "147.32.232.142" ) ) ) == true );
  assert ( z4 . add ( CRecA ( "courses", CIPv4 ( "147.32.232.158" ) ) ) == true );
  assert ( z4 . add ( CRecA ( "courses", CIPv4 ( "147.32.232.160" ) ) ) == true );
  assert ( z4 . add ( CRecA ( "courses", CIPv4 ( "147.32.232.159" ) ) ) == true );
  CZone z5 ( z4 );
  assert ( z4 . add ( CRecAAAA ( "progtest", CIPv6 ( "2001:718:2:2902:0:1:2:3" ) ) ) == true );
  assert ( z4 . add ( CRecAAAA ( "progtest", CIPv6 ( "2001:718:2:2902:1:2:3:4" ) ) ) == true );
  assert ( z5 . del ( CRecA ( "progtest", CIPv4 ( "147.32.232.142" ) ) ) == true );
  oss . str ( "" );
  oss << z4;
  assert ( oss . str () == 
    "fit.cvut.cz\n"
    " +- progtest A 147.32.232.142\n"
    " +- courses A 147.32.232.158\n"
    " +- courses A 147.32.232.160\n"
    " +- courses A 147.32.232.159\n"
    " +- progtest AAAA 2001:718:2:2902:0:1:2:3\n"
    " \\- progtest AAAA 2001:718:2:2902:1:2:3:4\n" );
  oss . str ( "" );
  oss << z5;
  assert ( oss . str () == 
    "fit.cvut.cz\n"
    " +- courses A 147.32.232.158\n"
    " +- courses A 147.32.232.160\n"
    " \\- courses A 147.32.232.159\n" );
  z5 = z4;
  assert ( z4 . add ( CRecMX ( "courses", "relay.fit.cvut.cz.", 0 ) ) == true );
  assert ( z4 . add ( CRecMX ( "courses", "relay2.fit.cvut.cz.", 10 ) ) == true );
  oss . str ( "" );
  oss << z4;
  assert ( oss . str () == 
    "fit.cvut.cz\n"
    " +- progtest A 147.32.232.142\n"
    " +- courses A 147.32.232.158\n"
    " +- courses A 147.32.232.160\n"
    " +- courses A 147.32.232.159\n"
    " +- progtest AAAA 2001:718:2:2902:0:1:2:3\n"
    " +- progtest AAAA 2001:718:2:2902:1:2:3:4\n"
    " +- courses MX 0 relay.fit.cvut.cz.\n"
    " \\- courses MX 10 relay2.fit.cvut.cz.\n" );
  oss . str ( "" );
  oss << z5;
  assert ( oss . str () == 
    "fit.cvut.cz\n"
    " +- progtest A 147.32.232.142\n"
    " +- courses A 147.32.232.158\n"
    " +- courses A 147.32.232.160\n"
    " +- courses A 147.32.232.159\n"
    " +- progtest AAAA 2001:718:2:2902:0:1:2:3\n"
    " \\- progtest AAAA 2001:718:2:2902:1:2:3:4\n" );

  return EXIT_SUCCESS;
}
#endif /* __PROGTEST__ */
