#ifndef __PROGTEST__
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <cassert>
#include <cctype>
#include <cmath>
#include <iostream>
#include <iomanip>
#include <sstream>
#include <set>
#include <list>
#include <map>
#include <vector>
#include <queue>
#include <string>
#include <algorithm>
#include <memory>
#include <functional>
#include <stdexcept>
#include <compare>
#include <iterator>
#endif /* __PROGTEST */

#ifndef __PROGTEST__
class CTimeStamp
{
  public:
                   CTimeStamp                              ( int               year,
                                                             int               month,
                                                             int               day,
                                                             int               hour,
                                                             int               minute,
                                                             int               sec );
    std::strong_ordering operator <=>                      ( const CTimeStamp & x ) const;
    bool                 operator ==                       ( const CTimeStamp & x ) const;
    friend std::ostream & operator <<                      ( std::ostream     & os,
                                                             const CTimeStamp & x );
};
//=================================================================================================
class CMailBody
{
  public:
                   CMailBody                               ( int               size,
                                                             const char        data[] );
     // copy cons/op=/destructor is correctly implemented in the testing environment
    friend std::ostream & operator <<                      ( std::ostream    & os,
                                                             const CMailBody & x )
    {
      return os << "mail body: " << x . m_Size << " B";
    }
  private:
    int            m_Size;
    char         * m_Data;
};
//=================================================================================================
class CAttach
{
  public:
                   CAttach                                 ( int               x )
      : m_X (x)
    {
    }
    void           addRef                                  ()
    { 
      m_RefCnt ++; 
    }
    void           release                                 ()
    { 
      if ( !--m_RefCnt ) 
        delete this; 
    }
  private:
    int            m_X;
    int            m_RefCnt = 1;
                   CAttach                                 ( const CAttach   & x );
    CAttach      & operator =                              ( const CAttach   & x );
                   ~CAttach                                () = default;
    friend std::ostream & operator <<                      ( std::ostream    & os,
                                                             const CAttach   & x )
    {
      return os << "attachment: " << x . m_X << " B";
    }
};
//=================================================================================================
#endif /* __PROGTEST__, DO NOT remove */

// Manages a single e-mail with reference-counted attachment.
// Copy/assignment correctly handle CAttach ref counting via addRef/release.
class CMail
{
  public:
                        CMail                              ( const CTimeStamp & timeStamp,
                                                             const std::string& from,
                                                             const CMailBody  & body,
                                                             CAttach          * attach )
      : m_TimeStamp ( timeStamp ),
        m_From ( from ),
        m_Body ( body ),
        m_Attach ( attach )
    {
      if ( m_Attach )
        m_Attach -> addRef ();
    }

                        CMail                              ( const CMail & src )
      : m_TimeStamp ( src . m_TimeStamp ),
        m_From ( src . m_From ),
        m_Body ( src . m_Body ),
        m_Attach ( src . m_Attach )
    {
      if ( m_Attach )
        m_Attach -> addRef ();
    }

    CMail             & operator =                         ( const CMail & src )
    {
      if ( this == &src )
        return *this;

      if ( m_Attach )
        m_Attach -> release ();

      m_TimeStamp = src . m_TimeStamp;
      m_From      = src . m_From;
      m_Body      = src . m_Body;
      m_Attach    = src . m_Attach;

      if ( m_Attach )
        m_Attach -> addRef ();

      return *this;
    }

                        ~CMail                             ()
    {
      if ( m_Attach )
        m_Attach -> release ();
    }

    const std::string   & from                             () const
    {
      return m_From;
    }

    const CMailBody     & body                             () const
    {
      return m_Body;
    }

    const CTimeStamp    & timeStamp                        () const
    {
      return m_TimeStamp;
    }

    CAttach             * attachment                       () const
    {
      if ( m_Attach )
        m_Attach -> addRef ();
      return m_Attach;
    }

    friend std::ostream & operator <<                      ( std::ostream     & os,
                                                             const CMail      & x )
    {
      os << x . m_TimeStamp << " "
         << x . m_From << " "
         << x . m_Body;

      if ( x . m_Attach )
        os << " + " << *x . m_Attach;

      return os;
    }

  private:
    CTimeStamp   m_TimeStamp;
    std::string  m_From;
    CMailBody    m_Body;
    CAttach    * m_Attach;
};

//=================================================================================================
class CMailBox
{
  public:
                          CMailBox                         ();
    bool                  delivery                         ( const CMail      & mail );
    bool                  newFolder                        ( const std::string& folderName );
    bool                  moveMail                         ( const std::string& fromFolder,
                                                             const std::string& toFolder );
    std::list<CMail>      listMail                         ( const std::string& folderName,
                                                             const CTimeStamp & from,
                                                             const CTimeStamp & to ) const;
    std::set<std::string> listAddr                         ( const CTimeStamp & from,
                                                             const CTimeStamp & to ) const;

  private:
    // Each folder is a multimap keyed by timestamp, which keeps mails
    // automatically sorted and allows O(log n) insertion and range queries.
    std::map<std::string, std::multimap<CTimeStamp, CMail>> m_Folders;
};

CMailBox::CMailBox ()
{
  m_Folders["inbox"];
}

// Creates a new empty folder with the given name.
// Returns false if a folder with that name already exists.
bool CMailBox::newFolder ( const std::string & folderName )
{
  return m_Folders . emplace ( folderName, std::multimap<CTimeStamp, CMail> () ) . second;
}

// Delivers a new mail into the inbox folder.
// Insertion into multimap is O(log n) and maintains sorted order by timestamp.
bool CMailBox::delivery ( const CMail & mail )
{
  m_Folders["inbox"] . emplace ( mail . timeStamp (), mail );
  return true;
}

// Returns a list of mails from the given folder whose timestamps
// fall within the inclusive interval [from, to].
// Uses lower_bound/upper_bound to jump directly to the relevant range — O(log n + result size).
std::list<CMail> CMailBox::listMail ( const std::string & folderName,
                                      const CTimeStamp  & from,
                                      const CTimeStamp  & to ) const
{
  std::list<CMail> result;

  auto folderIt = m_Folders . find ( folderName );
  if ( folderIt == m_Folders . end () )
    return result;

  const auto & folder = folderIt -> second;
  auto it    = folder . lower_bound ( from );
  auto itEnd = folder . upper_bound ( to );

  for ( ; it != itEnd; ++it )
    result . push_back ( it -> second );

  return result;
}

// Collects all unique sender addresses from mails across all folders
// whose timestamps fall within the inclusive interval [from, to].
// Uses lower_bound/upper_bound per folder for efficient range traversal.
std::set<std::string> CMailBox::listAddr ( const CTimeStamp & from,
                                           const CTimeStamp & to ) const
{
  std::set<std::string> result;

  for ( const auto & folder : m_Folders )
  {
    auto it    = folder . second . lower_bound ( from );
    auto itEnd = folder . second . upper_bound ( to );

    for ( ; it != itEnd; ++it )
      result . insert ( it -> second . from () );
  }

  return result;
}

// Moves all mails from fromFolder into toFolder, maintaining sorted order.
// After a successful move, fromFolder will be empty.
// Returns false if either folder does not exist.
bool CMailBox::moveMail ( const std::string & fromFolder,
                          const std::string & toFolder )
{
  auto sourceIt = m_Folders . find ( fromFolder );
  auto targetIt = m_Folders . find ( toFolder );

  if ( sourceIt == m_Folders . end () || targetIt == m_Folders . end () )
    return false;

  if ( sourceIt == targetIt )
    return true;

  // Merge source into target multimap, then clear source
  targetIt -> second . insert ( sourceIt -> second . begin (),
                                sourceIt -> second . end () );
  sourceIt -> second . clear ();

  return true;
}

//=================================================================================================
#ifndef __PROGTEST__
static std::string showMail ( const std::list<CMail> & l )
{
  std::ostringstream oss;
  for ( const auto & x : l )
    oss << x << std::endl;
  return oss . str ();
}
static std::string showUsers ( const std::set<std::string> & s )
{
  std::ostringstream oss;
  for ( const auto & x : s )
    oss << x << std::endl;
  return oss . str ();
}
int main ()
{
  CAttach * att;
  std::ostringstream oss;

  att = new CAttach ( 100 );
  CMail testMail ( CTimeStamp ( 2026, 1, 2, 12, 5, 0 ), "test@domain.cz", CMailBody ( 10, "test, test" ), att );
  att -> release ();
  assert ( testMail . timeStamp () == CTimeStamp ( 2026, 1, 2, 12, 5, 0 ) );
  assert ( testMail . from () == "test@domain.cz" );
  att = testMail . attachment ();
  oss << *att;
  att -> release ();
  assert ( oss . str () == "attachment: 100 B" );
  assert ( showMail ( { testMail } ) == "2026-01-02 12:05:00 test@domain.cz mail body: 10 B + attachment: 100 B\n" );

  CMailBox m0;
  assert ( m0 . delivery ( CMail ( CTimeStamp ( 2024, 3, 31, 15, 24, 13 ), "user1@fit.cvut.cz", CMailBody ( 14, "mail content 1" ), nullptr ) ) );
  assert ( m0 . delivery ( CMail ( CTimeStamp ( 2024, 3, 31, 15, 26, 23 ), "user2@fit.cvut.cz", CMailBody ( 22, "some different content" ), nullptr ) ) );
  att = new CAttach ( 200 );
  assert ( m0 . delivery ( CMail ( CTimeStamp ( 2024, 3, 31, 11, 23, 43 ), "boss1@fit.cvut.cz", CMailBody ( 14, "urgent message" ), att ) ) );
  assert ( m0 . delivery ( CMail ( CTimeStamp ( 2024, 3, 31, 18, 52, 27 ), "user1@fit.cvut.cz", CMailBody ( 14, "mail content 2" ), att ) ) );
  att -> release ();
  att = new CAttach ( 97 );
  assert ( m0 . delivery ( CMail ( CTimeStamp ( 2024, 3, 31, 16, 12, 48 ), "boss1@fit.cvut.cz", CMailBody ( 24, "even more urgent message" ), att ) ) );
  att -> release ();
  assert ( showMail ( m0 . listMail ( "inbox",
                      CTimeStamp ( 2000, 1, 1, 0, 0, 0 ),
                      CTimeStamp ( 2050, 12, 31, 23, 59, 59 ) ) ) == "2024-03-31 11:23:43 boss1@fit.cvut.cz mail body: 14 B + attachment: 200 B\n"
                        "2024-03-31 15:24:13 user1@fit.cvut.cz mail body: 14 B\n"
                        "2024-03-31 15:26:23 user2@fit.cvut.cz mail body: 22 B\n"
                        "2024-03-31 16:12:48 boss1@fit.cvut.cz mail body: 24 B + attachment: 97 B\n"
                        "2024-03-31 18:52:27 user1@fit.cvut.cz mail body: 14 B + attachment: 200 B\n" );
  assert ( showMail ( m0 . listMail ( "inbox",
                      CTimeStamp ( 2024, 3, 31, 15, 26, 23 ),
                      CTimeStamp ( 2024, 3, 31, 16, 12, 48 ) ) ) == "2024-03-31 15:26:23 user2@fit.cvut.cz mail body: 22 B\n"
                        "2024-03-31 16:12:48 boss1@fit.cvut.cz mail body: 24 B + attachment: 97 B\n" );
  assert ( showUsers ( m0 . listAddr ( CTimeStamp ( 2000, 1, 1, 0, 0, 0 ),
                       CTimeStamp ( 2050, 12, 31, 23, 59, 59 ) ) ) == "boss1@fit.cvut.cz\n"
                        "user1@fit.cvut.cz\n"
                        "user2@fit.cvut.cz\n" );
  assert ( showUsers ( m0 . listAddr ( CTimeStamp ( 2024, 3, 31, 15, 26, 23 ),
                       CTimeStamp ( 2024, 3, 31, 16, 12, 48 ) ) ) == "boss1@fit.cvut.cz\n"
                        "user2@fit.cvut.cz\n" );

  CMailBox m1;
  assert ( m1 . newFolder ( "work" ) );
  assert ( m1 . newFolder ( "spam" ) );
  assert ( !m1 . newFolder ( "spam" ) );
  assert ( m1 . delivery ( CMail ( CTimeStamp ( 2024, 3, 31, 15, 24, 13 ), "user1@fit.cvut.cz", CMailBody ( 14, "mail content 1" ), nullptr ) ) );
  att = new CAttach ( 500 );
  assert ( m1 . delivery ( CMail ( CTimeStamp ( 2024, 3, 31, 15, 26, 23 ), "user2@fit.cvut.cz", CMailBody ( 22, "some different content" ), att ) ) );
  att -> release ();
  assert ( m1 . delivery ( CMail ( CTimeStamp ( 2024, 3, 31, 11, 23, 43 ), "boss1@fit.cvut.cz", CMailBody ( 14, "urgent message" ), nullptr ) ) );
  att = new CAttach ( 468 );
  assert ( m1 . delivery ( CMail ( CTimeStamp ( 2024, 3, 31, 18, 52, 27 ), "user1@fit.cvut.cz", CMailBody ( 14, "mail content 2" ), att ) ) );
  att -> release ();
  assert ( m1 . delivery ( CMail ( CTimeStamp ( 2024, 3, 31, 16, 12, 48 ), "boss1@fit.cvut.cz", CMailBody ( 24, "even more urgent message" ), nullptr ) ) );
  assert ( showMail ( m1 . listMail ( "inbox",
                      CTimeStamp ( 2000, 1, 1, 0, 0, 0 ),
                      CTimeStamp ( 2050, 12, 31, 23, 59, 59 ) ) ) == "2024-03-31 11:23:43 boss1@fit.cvut.cz mail body: 14 B\n"
                        "2024-03-31 15:24:13 user1@fit.cvut.cz mail body: 14 B\n"
                        "2024-03-31 15:26:23 user2@fit.cvut.cz mail body: 22 B + attachment: 500 B\n"
                        "2024-03-31 16:12:48 boss1@fit.cvut.cz mail body: 24 B\n"
                        "2024-03-31 18:52:27 user1@fit.cvut.cz mail body: 14 B + attachment: 468 B\n" );
  assert ( showMail ( m1 . listMail ( "work",
                      CTimeStamp ( 2000, 1, 1, 0, 0, 0 ),
                      CTimeStamp ( 2050, 12, 31, 23, 59, 59 ) ) ) == "" );
  assert ( m1 . moveMail ( "inbox", "work" ) );
  assert ( showMail ( m1 . listMail ( "inbox",
                      CTimeStamp ( 2000, 1, 1, 0, 0, 0 ),
                      CTimeStamp ( 2050, 12, 31, 23, 59, 59 ) ) ) == "" );
  assert ( showMail ( m1 . listMail ( "work",
                      CTimeStamp ( 2000, 1, 1, 0, 0, 0 ),
                      CTimeStamp ( 2050, 12, 31, 23, 59, 59 ) ) ) == "2024-03-31 11:23:43 boss1@fit.cvut.cz mail body: 14 B\n"
                        "2024-03-31 15:24:13 user1@fit.cvut.cz mail body: 14 B\n"
                        "2024-03-31 15:26:23 user2@fit.cvut.cz mail body: 22 B + attachment: 500 B\n"
                        "2024-03-31 16:12:48 boss1@fit.cvut.cz mail body: 24 B\n"
                        "2024-03-31 18:52:27 user1@fit.cvut.cz mail body: 14 B + attachment: 468 B\n" );
  assert ( m1 . delivery ( CMail ( CTimeStamp ( 2024, 3, 31, 19, 24, 13 ), "user2@fit.cvut.cz", CMailBody ( 14, "mail content 4" ), nullptr ) ) );
  att = new CAttach ( 234 );
  assert ( m1 . delivery ( CMail ( CTimeStamp ( 2024, 3, 31, 13, 26, 23 ), "user3@fit.cvut.cz", CMailBody ( 9, "complains" ), att ) ) );
  att -> release ();
  assert ( showMail ( m1 . listMail ( "inbox",
                      CTimeStamp ( 2000, 1, 1, 0, 0, 0 ),
                      CTimeStamp ( 2050, 12, 31, 23, 59, 59 ) ) ) == "2024-03-31 13:26:23 user3@fit.cvut.cz mail body: 9 B + attachment: 234 B\n"
                        "2024-03-31 19:24:13 user2@fit.cvut.cz mail body: 14 B\n" );
  assert ( showMail ( m1 . listMail ( "work",
                      CTimeStamp ( 2000, 1, 1, 0, 0, 0 ),
                      CTimeStamp ( 2050, 12, 31, 23, 59, 59 ) ) ) == "2024-03-31 11:23:43 boss1@fit.cvut.cz mail body: 14 B\n"
                        "2024-03-31 15:24:13 user1@fit.cvut.cz mail body: 14 B\n"
                        "2024-03-31 15:26:23 user2@fit.cvut.cz mail body: 22 B + attachment: 500 B\n"
                        "2024-03-31 16:12:48 boss1@fit.cvut.cz mail body: 24 B\n"
                        "2024-03-31 18:52:27 user1@fit.cvut.cz mail body: 14 B + attachment: 468 B\n" );
  assert ( m1 . moveMail ( "inbox", "work" ) );
  assert ( showMail ( m1 . listMail ( "inbox",
                      CTimeStamp ( 2000, 1, 1, 0, 0, 0 ),
                      CTimeStamp ( 2050, 12, 31, 23, 59, 59 ) ) ) == "" );
  assert ( showMail ( m1 . listMail ( "work",
                      CTimeStamp ( 2000, 1, 1, 0, 0, 0 ),
                      CTimeStamp ( 2050, 12, 31, 23, 59, 59 ) ) ) == "2024-03-31 11:23:43 boss1@fit.cvut.cz mail body: 14 B\n"
                        "2024-03-31 13:26:23 user3@fit.cvut.cz mail body: 9 B + attachment: 234 B\n"
                        "2024-03-31 15:24:13 user1@fit.cvut.cz mail body: 14 B\n"
                        "2024-03-31 15:26:23 user2@fit.cvut.cz mail body: 22 B + attachment: 500 B\n"
                        "2024-03-31 16:12:48 boss1@fit.cvut.cz mail body: 24 B\n"
                        "2024-03-31 18:52:27 user1@fit.cvut.cz mail body: 14 B + attachment: 468 B\n"
                        "2024-03-31 19:24:13 user2@fit.cvut.cz mail body: 14 B\n" );

  return EXIT_SUCCESS;
}
#endif /* __PROGTEST__ */