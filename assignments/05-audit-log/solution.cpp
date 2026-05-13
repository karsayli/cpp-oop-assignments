#ifndef __PROGTEST__
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <cctype>
#include <cmath>
#include <cassert>
#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <list>
#include <set>
#include <map>
#include <unordered_set>
#include <unordered_map>
#include <stack>
#include <queue>
#include <deque>
#include <algorithm>
#include <memory>
#include <compare>
#include <stdexcept>
#include <optional>
using namespace std::literals;
#endif /* __PROGTEST__ */

// Date/time helpers
struct CTime {
    int m_year;
    int m_month;
    int m_day;
    int m_hour;
    int m_minute;
};

bool isLeapYear ( int year )
{
    if ( year % 400 == 0 ) return true;
    if ( year % 100 == 0 ) return false;
    return year % 4 == 0;
}

int daysInMonth ( int year, int month )
{
    static const int monthLengths[] = {
        31, 28, 31, 30, 31, 30,
        31, 31, 30, 31, 30, 31
    };

    if ( month < 1 || month > 12 )
        return 0;

    if ( month == 2 && isLeapYear ( year ) )
        return 29;

    return monthLengths[month - 1];
}

bool isValidTime ( const CTime & time )
{
    if ( time.m_month < 1 || time.m_month > 12 )
        return false;

    int maxDay = daysInMonth ( time.m_year, time.m_month );
    if ( time.m_day < 1 || time.m_day > maxDay )
        return false;

    if ( time.m_hour < 0 || time.m_hour > 23 )
        return false;

    if ( time.m_minute < 0 || time.m_minute > 59 )
        return false;

    return true;
}

// Returns -1, 0, or 1 for a < b, a == b, a > b respectively.
int compareTime ( const CTime & a, const CTime & b )
{
    if ( a.m_year   != b.m_year   ) return a.m_year   < b.m_year   ? -1 : 1;
    if ( a.m_month  != b.m_month  ) return a.m_month  < b.m_month  ? -1 : 1;
    if ( a.m_day    != b.m_day    ) return a.m_day    < b.m_day    ? -1 : 1;
    if ( a.m_hour   != b.m_hour   ) return a.m_hour   < b.m_hour   ? -1 : 1;
    if ( a.m_minute != b.m_minute ) return a.m_minute < b.m_minute ? -1 : 1;
    return 0;
}

// Count total days from year 0, day 0 up to (but not including) the given date.
long long countDaysBeforeDate ( int year, int month, int day )
{
    long long totalDays = 0;
    for ( int y = 0; y < year; ++y )
        totalDays += isLeapYear ( y ) ? 366 : 365;

    for ( int m = 1; m < month; ++m )
        totalDays += daysInMonth ( year, m );

    totalDays += day - 1;
    return totalDays;
}

long long timeToMinutes ( const CTime & time )
{
    long long totalDays = countDaysBeforeDate ( time.m_year, time.m_month, time.m_day );
    return totalDays * 24LL * 60LL + time.m_hour * 60LL + time.m_minute;
}

// Text-format parsing helpers

std::string trimLeft ( const std::string & text )
{
    size_t firstNonSpace = 0;
    while ( firstNonSpace < text.size()
            && std::isspace ( static_cast<unsigned char>( text[firstNonSpace] ) ) )
        ++firstNonSpace;
    return text.substr ( firstNonSpace );
}

bool parseDatePart ( const std::string & datePart, CTime & time )
{
    // Expected format: YYYY-MM-DD (exactly 10 characters)
    if ( datePart.size() != 10 )
        return false;

    if ( datePart[4] != '-' || datePart[7] != '-' )
        return false;

    for ( size_t i = 0; i < datePart.size(); ++i ) {
        if ( i == 4 || i == 7 ) continue;
        if ( ! std::isdigit ( static_cast<unsigned char>( datePart[i] ) ) )
            return false;
    }

    time.m_year  = std::stoi ( datePart.substr ( 0, 4 ) );
    time.m_month = std::stoi ( datePart.substr ( 5, 2 ) );
    time.m_day   = std::stoi ( datePart.substr ( 8, 2 ) );
    return true;
}

bool parseTimePart ( const std::string & timePart, CTime & time )
{
    // Expected format: HH:MI (exactly two digits after colon)
    size_t colonPos = timePart.find ( ':' );
    if ( colonPos == std::string::npos || colonPos == 0 )
        return false;

    if ( colonPos + 1 >= timePart.size() )
        return false;

    std::string hourPart   = timePart.substr ( 0, colonPos );
    std::string minutePart = timePart.substr ( colonPos + 1 );

    if ( minutePart.size() != 2 )
        return false;

    for ( char ch : hourPart )
        if ( ! std::isdigit ( static_cast<unsigned char>( ch ) ) ) return false;

    for ( char ch : minutePart )
        if ( ! std::isdigit ( static_cast<unsigned char>( ch ) ) ) return false;

    time.m_hour   = std::stoi ( hourPart );
    time.m_minute = std::stoi ( minutePart );
    return true;
}

bool parseTextLogEntry ( const std::string & line, std::string & name, CTime & time )
{
    std::istringstream iss ( line );
    std::string datePart, timePart;

    if ( ! ( iss >> datePart >> timePart ) )
        return false;

    if ( ! parseDatePart ( datePart, time ) )
        return false;

    if ( ! parseTimePart ( timePart, time ) )
        return false;

    std::getline ( iss, name );
    name = trimLeft ( name );

    if ( name.empty() )
        return false;

    return isValidTime ( time );
}

// Binary I/O helpers

bool readExact ( std::istream & in, char * buffer, std::streamsize count )
{
    in.read ( buffer, count );
    return in.gcount() == count;
}

unsigned short readUInt16LE ( std::istream & in )
{
    char bytes[2];
    if ( ! readExact ( in, bytes, 2 ) )
        throw std::runtime_error ( "invalid log" );

    return static_cast<unsigned short>( static_cast<unsigned char>( bytes[0] ) )
         | static_cast<unsigned short>( static_cast<unsigned char>( bytes[1] ) << 8 );
}

unsigned short readUInt16BE ( std::istream & in )
{
    char bytes[2];
    if ( ! readExact ( in, bytes, 2 ) )
        throw std::runtime_error ( "invalid log" );

    return static_cast<unsigned short>( static_cast<unsigned char>( bytes[0] ) << 8 )
         | static_cast<unsigned short>( static_cast<unsigned char>( bytes[1] ) );
}

unsigned int readUInt32LE ( std::istream & in )
{
    char bytes[4];
    if ( ! readExact ( in, bytes, 4 ) )
        throw std::runtime_error ( "invalid log" );

    return static_cast<unsigned int>( static_cast<unsigned char>( bytes[0] ) )
         | ( static_cast<unsigned int>( static_cast<unsigned char>( bytes[1] ) ) << 8 )
         | ( static_cast<unsigned int>( static_cast<unsigned char>( bytes[2] ) ) << 16 )
         | ( static_cast<unsigned int>( static_cast<unsigned char>( bytes[3] ) ) << 24 );
}

unsigned int readUInt32BE ( std::istream & in )
{
    char bytes[4];
    if ( ! readExact ( in, bytes, 4 ) )
        throw std::runtime_error ( "invalid log" );

    return ( static_cast<unsigned int>( static_cast<unsigned char>( bytes[0] ) ) << 24 )
         | ( static_cast<unsigned int>( static_cast<unsigned char>( bytes[1] ) ) << 16 )
         | ( static_cast<unsigned int>( static_cast<unsigned char>( bytes[2] ) ) << 8 )
         |   static_cast<unsigned int>( static_cast<unsigned char>( bytes[3] ) );
}

std::string readString ( std::istream & in, unsigned int length )
{
    std::string result ( length, '\0' );
    if ( length == 0 )
        return result;

    if ( ! readExact ( in, &result[0], length ) )
        throw std::runtime_error ( "invalid log" );

    return result;
}

// Decode a 32-bit packed date-time word.
// Bit layout (from spec):
//   bits 31-20: year (12 bits)
//   bits 19-16: month (4 bits)
//   bits 15-11: day (5 bits)
//   bits 10-6 : hour (5 bits)
//   bits  5-0 : minute (6 bits)
bool decodePackedDateTime ( unsigned int packed, CTime & time )
{
    time.m_minute = static_cast<int>( packed        & 0x3F  );  // bits 5-0
    time.m_hour   = static_cast<int>( ( packed >> 6  ) & 0x1F );  // bits 10-6
    time.m_day    = static_cast<int>( ( packed >> 11 ) & 0x1F );  // bits 15-11
    time.m_month  = static_cast<int>( ( packed >> 16 ) & 0x0F );  // bits 19-16
    time.m_year   = static_cast<int>( ( packed >> 20 ) & 0xFFF ); // bits 31-20
    return isValidTime ( time );
}

class CAuditFilter
{
  public:
    explicit CAuditFilter ( std::string zoneName )
      : m_zoneName ( std::move ( zoneName ) )
    {
    }

    // Set an inclusive lower bound on the time a visitor could be at the zone.
    CAuditFilter & notBefore ( int year, int month, int day, int hour, int minute )
    {
        m_notBefore = CTime{ year, month, day, hour, minute };
        return *this;
    }

    // Set an inclusive upper bound on the time a visitor could be at the zone.
    CAuditFilter & notAfter ( int year, int month, int day, int hour, int minute )
    {
        m_notAfter = CTime{ year, month, day, hour, minute };
        return *this;
    }

    const std::string & zone () const
    {
        return m_zoneName;
    }

    const std::optional<CTime> & from () const
    {
        return m_notBefore;
    }

    const std::optional<CTime> & to () const
    {
        return m_notAfter;
    }

  private:
    std::string          m_zoneName;
    std::optional<CTime> m_notBefore;
    std::optional<CTime> m_notAfter;
};

class CVisitorLog
{
  public:
    // A single entry/exit pair for one person.
    // Times stored as minutes since epoch for faster comparison.
    struct CVisit {
        std::string m_name;
        std::string m_entryZone;
        std::string m_exitZone;
        long long   m_entryMinutes;
        long long   m_exitMinutes;
        bool        m_hasExit;
    };

    explicit CVisitorLog ( const std::map<std::string, std::vector<std::string>> & graph )
      : m_graph ( graph )
    {
    }

    // Search for people who could have been in filter.zone() during the
    // (optionally bounded) time interval specified by the filter.
    std::set<std::string> search ( const CAuditFilter & filter ) const
    {
        std::set<std::string> result;
        const std::string & targetZone = filter.zone();

        // Local cache for BFS distances — reused across visits within one search call.
        std::map<std::pair<std::string, std::string>, int> distCache;

        // Convert filter bounds to minutes once, to avoid repeated conversion.
        std::optional<long long> fromMinutes;
        std::optional<long long> toMinutes;

        if ( filter.from() )
            fromMinutes = timeToMinutes ( filter.from().value() );

        if ( filter.to() )
            toMinutes = timeToMinutes ( filter.to().value() );

        for ( const CVisit & visit : m_visits ) {
            // Minimum travel time from entry perimeter zone to target zone.
            int distToTarget = distanceBetweenCached ( visit.m_entryZone, targetZone, distCache );
            if ( distToTarget == -1 )
                continue; // target zone unreachable from entry zone

            // The earliest moment the person could be at the target zone.
            long long earliestAtTarget = visit.m_entryMinutes + distToTarget;

            if ( visit.m_hasExit ) {
                // Minimum travel time from target zone back to exit perimeter zone.
                int distFromTarget = distanceBetweenCached ( targetZone, visit.m_exitZone, distCache );
                if ( distFromTarget == -1 )
                    continue; // exit zone unreachable from target zone

                // The latest moment the person could still be at the target zone.
                long long latestAtTarget = visit.m_exitMinutes - distFromTarget;

                // Earliest must not exceed latest — otherwise the visit is impossible.
                if ( earliestAtTarget > latestAtTarget )
                    continue;

                // Check that the possible presence window overlaps the filter interval.
                if ( fromMinutes && latestAtTarget < fromMinutes.value() )
                    continue;

                if ( toMinutes && earliestAtTarget > toMinutes.value() )
                    continue;
            }
            else {
                // No exit recorded; we can only check the "not after" bound.
                if ( toMinutes && earliestAtTarget > toMinutes.value() )
                    continue;
            }

            result.insert ( visit.m_name );
        }

        return result;
    }

    void addVisit ( const CVisit & visit )
    {
        m_visits.push_back ( visit );
    }

  private:
    // Cache-aware wrapper: checks local cache before running BFS.
    int distanceBetweenCached (
        const std::string & fromZone,
        const std::string & toZone,
        std::map<std::pair<std::string, std::string>, int> & cache
    ) const
    {
        auto key = std::make_pair ( fromZone, toZone );
        auto it = cache.find ( key );
        if ( it != cache.end() )
            return it->second;

        int dist = distanceBetween ( fromZone, toZone );
        cache[key] = dist;
        return dist;
    }

    // BFS to find the minimum number of gates between fromZone and toZone.
    // Each gate crossing takes 1 minute (security level 1 assumed).
    // Returns -1 if toZone is unreachable.
    int distanceBetween ( const std::string & fromZone, const std::string & toZone ) const
    {
        if ( fromZone == toZone )
            return 0;

        std::queue<std::string> q;
        std::unordered_map<std::string, int> visited;

        q.push ( fromZone );
        visited[fromZone] = 0;

        while ( ! q.empty() ) {
            std::string current = q.front();
            q.pop();

            auto it = m_graph.find ( current );
            if ( it == m_graph.end() )
                continue;

            int currentDist = visited[current];

            for ( const std::string & neighbour : it->second ) {
                if ( visited.find ( neighbour ) != visited.end() )
                    continue;

                int nextDist = currentDist + 1;
                if ( neighbour == toZone )
                    return nextDist;

                visited[neighbour] = nextDist;
                q.push ( neighbour );
            }
        }

        return -1; // unreachable
    }

    std::vector<CVisit> m_visits;
    std::map<std::string, std::vector<std::string>> m_graph;
};

class CMilBase
{
  public:
    CMilBase () = default;

    // Read the zone-graph description from a text file.
    // Each line: zoneA zoneB securityLevel
    // Throws std::runtime_error on missing file or invalid content.
    void readBase ( const std::string & baseFilename )
    {
        std::ifstream file ( baseFilename );
        if ( ! file )
            throw std::runtime_error ( "cannot open file" );

        std::string line;
        while ( std::getline ( file, line ) ) {
            // Blank or whitespace-only lines are invalid.
            bool onlySpaces = true;
            for ( char ch : line ) {
                if ( ! std::isspace ( static_cast<unsigned char>( ch ) ) ) {
                    onlySpaces = false;
                    break;
                }
            }

            if ( onlySpaces )
                throw std::runtime_error ( "invalid file" );

            std::istringstream iss ( line );
            std::string zone1, zone2, extra;
            int security;

            if ( ! ( iss >> zone1 >> zone2 >> security ) )
                throw std::runtime_error ( "invalid file" );

            // No extra tokens allowed on the line.
            if ( iss >> extra )
                throw std::runtime_error ( "invalid file" );

            if ( security < 1 || security > 9 )
                throw std::runtime_error ( "invalid file" );

            // Store bidirectional edges between the two zones, avoiding duplicates.
            auto & neighbours1 = m_graph[zone1];
            if ( std::find ( neighbours1.begin(), neighbours1.end(), zone2 ) == neighbours1.end() )
                neighbours1.push_back ( zone2 );

            auto & neighbours2 = m_graph[zone2];
            if ( std::find ( neighbours2.begin(), neighbours2.end(), zone1 ) == neighbours2.end() )
                neighbours2.push_back ( zone1 );
        }

        if ( file.bad() )
            throw std::runtime_error ( "invalid file" );
    }

    // Read a (possibly mixed-format) log file and return a CVisitorLog for querying.
    // Throws std::runtime_error on missing file or invalid content.
    CVisitorLog processLog ( const std::string & logFilename )
    {
        CVisitorLog log ( m_graph );

        std::ifstream file ( logFilename, std::ios::binary );
        if ( ! file )
            throw std::runtime_error ( "cannot open file" );

        // Raw events collected from all gate sections before pairing.
        std::vector<CPerimeterEvent> allEvents;

        while ( true ) {
            char formatBytes[4];
            file.read ( formatBytes, 4 );

            if ( file.gcount() == 0 )
                break; // clean EOF between sections

            if ( file.gcount() != 4 )
                throw std::runtime_error ( "invalid log" ); // partial header

            if ( std::memcmp ( formatBytes, "TEXT", 4 ) == 0 ) {
                // TEXT format
                parseTextSection ( file, allEvents );
            }
            else if ( static_cast<unsigned char>( formatBytes[0] ) == 0x49
                   && static_cast<unsigned char>( formatBytes[1] ) == 0x49
                   && static_cast<unsigned char>( formatBytes[2] ) == 0x49
                   && static_cast<unsigned char>( formatBytes[3] ) == 0x49 ) {
                // Binary little-endian format (IIII = 0x49*4)
                parseBinarySection ( file, allEvents, false );
            }
            else if ( static_cast<unsigned char>( formatBytes[0] ) == 0x4D
                   && static_cast<unsigned char>( formatBytes[1] ) == 0x4D
                   && static_cast<unsigned char>( formatBytes[2] ) == 0x4D
                   && static_cast<unsigned char>( formatBytes[3] ) == 0x4D ) {
                // Binary big-endian format (MMMM = 0x4D*4)
                parseBinarySection ( file, allEvents, true );
            }
            else {
                throw std::runtime_error ( "invalid log" );
            }
        }

        // Group events by person name, then pair them up as (entry, exit) visits.
        // The spec says: 1st event = enter, 2nd = exit, 3rd = enter again, etc.
        std::map<std::string, std::vector<CPerimeterEvent>> eventsByPerson;
        for ( const auto & event : allEvents )
            eventsByPerson[event.m_name].push_back ( event );

        for ( auto & [name, personEvents] : eventsByPerson ) {
            // Sort chronologically before pairing.
            std::sort ( personEvents.begin(), personEvents.end(),
                [] ( const CPerimeterEvent & a, const CPerimeterEvent & b ) {
                    return compareTime ( a.m_time, b.m_time ) < 0;
                } );

            size_t i = 0;
            for ( ; i + 1 < personEvents.size(); i += 2 ) {
                const CPerimeterEvent & entry = personEvents[i];
                const CPerimeterEvent & exit  = personEvents[i + 1];

                log.addVisit ( {
                    name,
                    entry.m_zone,
                    exit.m_zone,
                    timeToMinutes ( entry.m_time ),
                    timeToMinutes ( exit.m_time ),
                    true
                } );
            }

            // Odd number of events: the last one has no matching exit.
            if ( i < personEvents.size() ) {
                const CPerimeterEvent & entry = personEvents[i];
                long long entryMinutes = timeToMinutes ( entry.m_time );

                log.addVisit ( {
                    name,
                    entry.m_zone,
                    "",
                    entryMinutes,
                    entryMinutes,
                    false
                } );
            }
        }

        return log;
    }

  private:
    // A single perimeter gate event — one person passing through one gate.
    struct CPerimeterEvent {
        std::string m_name;
        std::string m_zone;
        CTime       m_time;
    };

    // Parse a TEXT format gate section and append events to allEvents.
    void parseTextSection ( std::istream & file, std::vector<CPerimeterEvent> & allEvents )
    {
        std::string headerRest;
        if ( ! std::getline ( file, headerRest ) )
            throw std::runtime_error ( "invalid log" );

        std::istringstream headerStream ( headerRest );
        std::string zone;
        unsigned int entryCount;
        std::string extra;

        if ( ! ( headerStream >> zone >> entryCount ) )
            throw std::runtime_error ( "invalid log" );

        // No extra tokens allowed on the header line.
        if ( headerStream >> extra )
            throw std::runtime_error ( "invalid log" );

        for ( unsigned int i = 0; i < entryCount; ++i ) {
            std::string entryLine;
            if ( ! std::getline ( file, entryLine ) )
                throw std::runtime_error ( "invalid log" );

            std::string name;
            CTime time{};
            if ( ! parseTextLogEntry ( entryLine, name, time ) )
                throw std::runtime_error ( "invalid log" );

            allEvents.push_back ( { name, zone, time } );
        }
    }

    // Parse a binary gate section (little-endian or big-endian) and append events.
    void parseBinarySection ( std::istream & file, std::vector<CPerimeterEvent> & allEvents, bool bigEndian )
    {
        unsigned short zoneLength = bigEndian ? readUInt16BE ( file ) : readUInt16LE ( file );
        std::string zone = readString ( file, zoneLength );
        unsigned int entryCount = bigEndian ? readUInt32BE ( file ) : readUInt32LE ( file );

        for ( unsigned int i = 0; i < entryCount; ++i ) {
            unsigned int packed = bigEndian ? readUInt32BE ( file ) : readUInt32LE ( file );

            CTime time{};
            if ( ! decodePackedDateTime ( packed, time ) )
                throw std::runtime_error ( "invalid log" );

            unsigned short nameLength = bigEndian ? readUInt16BE ( file ) : readUInt16LE ( file );
            std::string name = readString ( file, nameLength );

            if ( name.empty() )
                throw std::runtime_error ( "invalid log" );

            allEvents.push_back ( { name, zone, time } );
        }
    }

    // Zone graph: zone -> list of neighbouring zones.
    std::map<std::string, std::vector<std::string>> m_graph;
};

#ifndef __PROGTEST__
void basicTests ( const CVisitorLog & log )
{
    assert ( log.search ( CAuditFilter ( "headquarters" ) )
             == ( std::set<std::string>{ "Alice Cooper", "George Peterson", "Henry Montgomery", "Jane Bush", "John Smith", "Tim Cook", "Robert Smith" } ) );
    assert ( log.search ( CAuditFilter ( "flyingSaucerHangar" ) )
             == ( std::set<std::string>{ "Alice Cooper", "Henry Montgomery", "Jane Bush", "John Smith", "Robert Smith" } ) );
    assert ( log.search ( CAuditFilter ( "flyingSaucerHangar" ).notAfter ( 2026, 3, 10, 8, 0 ) )
             == ( std::set<std::string>{ "Henry Montgomery", "Robert Smith" } ) );
    assert ( log.search ( CAuditFilter ( "flyingSaucerHangar" ).notBefore ( 2026, 3, 11, 12, 0 ) )
             == ( std::set<std::string>{ "Henry Montgomery", "Jane Bush", "John Smith" } ) );
    assert ( log.search ( CAuditFilter ( "flyingSaucerHangar" ).notBefore ( 2026, 3, 10, 9, 0 ).notAfter ( 2026, 3, 10, 13, 0 ) )
             == ( std::set<std::string>{ "Alice Cooper", "Henry Montgomery", "Jane Bush", "John Smith" } ) );
    assert ( log.search ( CAuditFilter ( "flyingSaucerHangar" ).notBefore ( 2026, 3, 10, 9, 5 ).notAfter ( 2026, 3, 10, 9, 5 ) )
             == ( std::set<std::string>{ "Henry Montgomery" } ) );
    assert ( log.search ( CAuditFilter ( "flyingSaucerHangar" ).notBefore ( 2026, 3, 10, 9, 6 ).notAfter ( 2026, 3, 10, 9, 6 ) )
             == ( std::set<std::string>{ "Henry Montgomery", "John Smith" } ) );
    assert ( log.search ( CAuditFilter ( "flyingSaucerHangar" ).notBefore ( 2026, 3, 10, 9, 24 ).notAfter ( 2026, 3, 10, 9, 24 ) )
             == ( std::set<std::string>{ "Alice Cooper", "Henry Montgomery", "John Smith" } ) );
    assert ( log.search ( CAuditFilter ( "flyingSaucerHangar" ).notBefore ( 2026, 3, 10, 9, 25 ).notAfter ( 2026, 3, 10, 9, 25 ) )
             == ( std::set<std::string>{ "Alice Cooper", "Henry Montgomery" } ) );
    assert ( log.search ( CAuditFilter ( "flyingSaucerHangar" ).notBefore ( 2024, 2, 1, 0, 0 ).notAfter ( 2024, 3, 31, 0, 0 ) )
             == ( std::set<std::string>{ "Robert Smith", "Henry Montgomery" } ) );
    assert ( log.search ( CAuditFilter ( "flyingSaucerHangar" ).notBefore ( 2025, 2, 1, 0, 0 ).notAfter ( 2025, 3, 31, 0, 0 ) )
             == ( std::set<std::string>{ "Henry Montgomery" } ) );
    assert ( log.search ( CAuditFilter ( "privateParking" ) )
             == ( std::set<std::string>{ "<classified>" } ) );
}

int main ()
{
    CMilBase b;
    b.readBase ( "base.txt" );

    for ( const char * fn : { "in1.log", "in2.log", "in3.log" } )
        basicTests ( b.processLog ( fn ) );

    return EXIT_SUCCESS;
}
#endif /* __PROGTEST__ */