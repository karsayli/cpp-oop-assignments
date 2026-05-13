#ifndef __PROGTEST__
#include <cassert>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <cstdint>
#include <iostream>
#endif /* __PROGTEST__ */

// In-memory binary file with support for saved versions.
// Uses shared storage with reference counting and copy-on-write
// to avoid unnecessary deep copies.
class CFile
{
  public:
    CFile ()
      : m_Buffer ( nullptr ),
        m_Size ( 0 ),
        m_Pos ( 0 ),
        m_Versions ( nullptr )
    {
    }

    CFile ( const CFile & srcFile )
      : m_Buffer ( srcFile . m_Buffer ),
        m_Size ( srcFile . m_Size ),
        m_Pos ( srcFile . m_Pos ),
        m_Versions ( nullptr )
    {
      retainBuffer ( m_Buffer );
      m_Versions = copyVersions ( srcFile . m_Versions );
    }

    ~CFile ()
    {
      releaseBuffer ( m_Buffer );
      deleteVersions ();
    }

    CFile & operator = ( const CFile & srcFile )
    {
      if ( this == &srcFile )
        return *this;

      releaseBuffer ( m_Buffer );
      deleteVersions ();

      m_Buffer = srcFile . m_Buffer;
      m_Size = srcFile . m_Size;
      m_Pos = srcFile . m_Pos;

      retainBuffer ( m_Buffer );
      m_Versions = copyVersions ( srcFile . m_Versions );

      return *this;
    }

    bool seek ( size_t offset )
    {
      if ( offset > m_Size )
        return false;

      m_Pos = offset;
      return true;
    }

    size_t read ( uint8_t dst[], size_t bytes )
    {
      if ( !m_Buffer || m_Pos >= m_Size )
        return 0;

      size_t available = m_Size - m_Pos;
      size_t toRead = ( bytes < available ) ? bytes : available;

      if ( toRead > 0 )
        memcpy ( dst, m_Buffer -> m_Data + m_Pos, toRead );

      m_Pos += toRead;
      return toRead;
    }

    size_t write ( const uint8_t src[], size_t bytes )
    {
      size_t needed = m_Pos + bytes;
      ensureCapacity ( needed );

      if ( bytes > 0 )
        memcpy ( m_Buffer -> m_Data + m_Pos, src, bytes );

      m_Pos += bytes;

      if ( m_Pos > m_Size )
        m_Size = m_Pos;

      return bytes;
    }

    void truncate ()
    {
      if ( m_Buffer && m_Buffer -> m_RefCnt > 1 )
        detachIfShared ();

      m_Size = m_Pos;
    }

    size_t fileSize () const
    {
      return m_Size;
    }

    // Save the current logical state. The data itself remains shared
    // and is reference-counted.
    void addVersion ()
    {
      TVersion * newVersion = new TVersion;
      newVersion -> m_Buffer = m_Buffer;
      newVersion -> m_Size = m_Size;
      newVersion -> m_Pos = m_Pos;
      newVersion -> m_Next = m_Versions;

      retainBuffer ( newVersion -> m_Buffer );
      m_Versions = newVersion;
    }

    // Restore the latest saved state. Retain the version buffer first
    // so it remains valid after removing the version node.
    bool undoVersion ()
    {
      if ( !m_Versions )
        return false;

      TVersion * latestVersion = m_Versions;
      m_Versions = m_Versions -> m_Next;

      retainBuffer ( latestVersion -> m_Buffer );
      releaseBuffer ( m_Buffer );

      m_Buffer = latestVersion -> m_Buffer;
      m_Size = latestVersion -> m_Size;
      m_Pos = latestVersion -> m_Pos;

      releaseBuffer ( latestVersion -> m_Buffer );
      delete latestVersion;

      return true;
    }

  private:
    // Shared data buffer. Multiple files/versions may reference
    // the same storage until a modification requires detaching.
    struct TData
    {
      uint8_t * m_Data;
      size_t    m_Capacity;
      size_t    m_RefCnt;
    };
    
    // Saved file state. Keeps logical file metadata and a reference
    // to shared storage instead of duplicating the entire file.
    struct TVersion
    {
      TData *   m_Buffer;
      size_t    m_Size;
      size_t    m_Pos;
      TVersion * m_Next;
    };

    TData *   m_Buffer;
    size_t    m_Size;
    size_t    m_Pos;
    TVersion * m_Versions;

    // Ensures private writable storage with sufficient capacity.
    void ensureCapacity ( size_t needed )
    {
      if ( needed == 0 )
        return;

      if ( !m_Buffer )
      {
        size_t newCapacity = 16;
        while ( newCapacity < needed )
          newCapacity *= 2;

        m_Buffer = createBuffer ( newCapacity );
        return;
      }

      if ( m_Buffer -> m_RefCnt > 1 )
        detachIfShared ();

      if ( needed <= m_Buffer -> m_Capacity )
        return;

      size_t newCapacity = m_Buffer -> m_Capacity;
      while ( newCapacity < needed )
        newCapacity *= 2;

      TData * newBuffer = createBuffer ( newCapacity );

      if ( m_Size > 0 )
        memcpy ( newBuffer -> m_Data, m_Buffer -> m_Data, m_Size );

      releaseBuffer ( m_Buffer );
      m_Buffer = newBuffer;
    }
    
    // Copy-on-write: if the buffer is shared, create a private copy
    // before modifying the file contents.
    void detachIfShared ()
    {
      if ( !m_Buffer || m_Buffer -> m_RefCnt == 1 )
        return;

      TData * newBuffer = createBuffer ( m_Buffer -> m_Capacity );

      if ( m_Size > 0 )
        memcpy ( newBuffer -> m_Data, m_Buffer -> m_Data, m_Size );

      releaseBuffer ( m_Buffer );
      m_Buffer = newBuffer;
    }

    TData * createBuffer ( size_t capacity )
    {
      TData * buffer = new TData;
      buffer -> m_Capacity = capacity;
      buffer -> m_RefCnt = 1;

      if ( capacity == 0 )
        buffer -> m_Data = nullptr;
      else
        buffer -> m_Data = new uint8_t[capacity];

      return buffer;
    }

    void retainBuffer ( TData * buffer )
    {
      if ( buffer )
        buffer -> m_RefCnt ++;
    }

    // Release one reference. The shared buffer is freed only when
    // no file or saved version still points to it.
    void releaseBuffer ( TData * buffer )
    {
      if ( !buffer )
        return;

      buffer -> m_RefCnt --;

      if ( buffer -> m_RefCnt == 0 )
      {
        delete [] buffer -> m_Data;
        delete buffer;
      }
    }
    
    // Copy the version list structure while keeping the underlying
    // data buffers shared and reference-counted.
    TVersion * copyVersions ( const TVersion * src )
    {
      if ( !src )
        return nullptr;

      TVersion * head = new TVersion;
      head -> m_Buffer = src -> m_Buffer;
      head -> m_Size = src -> m_Size;
      head -> m_Pos = src -> m_Pos;
      head -> m_Next = nullptr;
      retainBuffer ( head -> m_Buffer );

      TVersion * tail = head;
      src = src -> m_Next;

      while ( src )
      {
        TVersion * node = new TVersion;
        node -> m_Buffer = src -> m_Buffer;
        node -> m_Size = src -> m_Size;
        node -> m_Pos = src -> m_Pos;
        node -> m_Next = nullptr;
        retainBuffer ( node -> m_Buffer );

        tail -> m_Next = node;
        tail = node;
        src = src -> m_Next;
      }

      return head;
    }

    void deleteVersions ()
    {
      while ( m_Versions )
      {
        TVersion * nextVersion = m_Versions -> m_Next;
        releaseBuffer ( m_Versions -> m_Buffer );
        delete m_Versions;
        m_Versions = nextVersion;
      }
    }
};

#ifndef __PROGTEST__
bool writeTest ( CFile & x, const std::initializer_list<uint8_t> & data, size_t wrLen )
{
  return x . write ( data . begin (), data . size () ) == wrLen;
}

bool readTest ( CFile & x, const std::initializer_list<uint8_t> & data, size_t rdLen )
{
  uint8_t tmp[100];
  uint32_t idx = 0;

  if ( x . read ( tmp, rdLen ) != data . size () )
    return false;

  for ( auto v : data )
    if ( tmp[idx++] != v )
      return false;

  return true;
}

int main ()
{
  CFile f0;

  assert ( writeTest ( f0, { 10, 20, 30 }, 3 ) );
  assert ( f0 . fileSize () == 3 );
  assert ( writeTest ( f0, { 60, 70, 80 }, 3 ) );
  assert ( f0 . fileSize () == 6 );
  assert ( f0 . seek ( 2 ) );
  assert ( writeTest ( f0, { 5, 4 }, 2 ) );
  assert ( f0 . fileSize () == 6 );
  assert ( f0 . seek ( 1 ) );
  assert ( readTest ( f0, { 20, 5, 4, 70, 80 }, 7 ) );
  assert ( f0 . seek ( 3 ) );
  f0 . addVersion ();
  assert ( f0 . seek ( 6 ) );
  assert ( writeTest ( f0, { 100, 101, 102, 103 }, 4 ) );
  f0 . addVersion ();
  assert ( f0 . seek ( 5 ) );
  CFile f1 ( f0 );
  f0 . truncate ();
  assert ( f0 . seek ( 0 ) );
  assert ( readTest ( f0, { 10, 20, 5, 4, 70 }, 20 ) );
  assert ( f0 . undoVersion () );
  assert ( f0 . seek ( 0 ) );
  assert ( readTest ( f0, { 10, 20, 5, 4, 70, 80, 100, 101, 102, 103 }, 20 ) );
  assert ( f0 . undoVersion () );
  assert ( f0 . seek ( 0 ) );
  assert ( readTest ( f0, { 10, 20, 5, 4, 70, 80 }, 20 ) );
  assert ( !f0 . seek ( 100 ) );
  assert ( writeTest ( f1, { 200, 210, 220 }, 3 ) );
  assert ( f1 . seek ( 0 ) );
  assert ( readTest ( f1, { 10, 20, 5, 4, 70, 200, 210, 220, 102, 103 }, 20 ) );
  assert ( f1 . undoVersion () );
  assert ( f1 . undoVersion () );
  assert ( readTest ( f1, { 4, 70, 80 }, 20 ) );
  assert ( !f1 . undoVersion () );

  return EXIT_SUCCESS;
}
#endif /* __PROGTEST__ */