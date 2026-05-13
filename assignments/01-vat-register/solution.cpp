#ifndef __PROGTEST__
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <cctype>
#include <cmath>
#include <cassert>
#include <iostream> 
#include <iomanip> 
#include <string>
#include <vector>
#include <list>
#include <algorithm>
#include <memory>
#endif /* __PROGTEST__ */

class CVATRegister
{
  public:
    CVATRegister   ();

    ~CVATRegister  ();

    bool newCompany ( const std::string & name,  const std::string & addr,  const std::string & taxID ); 

    bool cancelCompany (const std::string  & name, const std::string  & addr );

    bool cancelCompany ( const std::string  & taxID );

    bool invoice ( const std::string & taxID, unsigned int amount );

    bool invoice ( const std::string & name, const std::string & addr, unsigned int amount );

    bool auditCompany ( const std::string & name, const std::string & addr, unsigned int & sumIncome ) const;

    bool auditCompany ( const std::string & taxID, unsigned int & sumIncome ) const;

    bool firstCompany ( std::string & name, std::string & addr ) const;

    bool nextCompany ( std::string & name, std::string & addr ) const;

    unsigned int  medianInvoice  () const;

  private:
    struct Company {
      std::string taxID;
      std::string name, addr;
      unsigned int income;
    };

    std::vector<Company*> companiesByTaxID;
    std::vector<Company*> companiesByNameAddr;
    std::vector<unsigned int> allInvoices;

    std::string toLowerCase(std::string text) const {
    for (size_t i = 0; i < text.length(); i++) {
        text[i] = std::tolower(static_cast<unsigned char>(text[i]));
    }
    return text;
    }

    //Binary search(O(log n)) helper function by taxID: This helper function performs binary search on the sorted vector and returns the lower bound position of the company identified by taxID.
    size_t lowerBoundByTaxID(const std::string & searchID) const {
    
    size_t left = 0;
    size_t right = companiesByTaxID.size();
     
    while (left < right) {
      size_t mid = (left + right) / 2;
      if (companiesByTaxID[mid]->taxID < searchID) {
        left = mid + 1;
      } else {
        right = mid;
      } 
    }
    return left;
  }
  

  int compareNameAddr(const std::string & name1, const std::string & addr1,
                     const std::string & name2, const std::string & addr2) const {
    std::string lowerName1 = toLowerCase(name1);
    std::string lowerAddr1 = toLowerCase(addr1);
    std::string lowerName2 = toLowerCase(name2);
    std::string lowerAddr2 = toLowerCase(addr2);

    if (lowerName1 < lowerName2)
        return -1;
    if (lowerName1 > lowerName2)
        return 1;
    if (lowerAddr1 < lowerAddr2)
        return -1;
    if (lowerAddr1 > lowerAddr2)
        return 1;
    return 0;
  }
  
  //Binary search(O(log n)) helper function by name + addr: This helper function performs binary search on the sorted vector and returns the lower bound position of the company identified by name and address.
size_t lowerBoundByNameAddr(const std::string & name, const std::string & addr) const {
    size_t left = 0;
    size_t right = companiesByNameAddr.size();

    while (left < right) {
        size_t mid = (left + right) / 2;
        if (compareNameAddr(companiesByNameAddr[mid]->name,
                            companiesByNameAddr[mid]->addr,
                            name,
                            addr) < 0) {
            left = mid + 1;
        } else {
            right = mid;
        }
    }
    return left;
  }
};

CVATRegister::CVATRegister() {
}

CVATRegister::~CVATRegister() {
    for (size_t i = 0; i < companiesByTaxID.size(); i++) {
        delete companiesByTaxID[i];
    }
}

// duplicate check
bool CVATRegister::newCompany(const std::string & name, const std::string & addr, const std::string & taxID) {
    size_t taxPos = lowerBoundByTaxID(taxID); 
    if (taxPos < companiesByTaxID.size()) {
      if (companiesByTaxID[taxPos]->taxID == taxID) {
          return false;
      }
    }

    size_t namePos = lowerBoundByNameAddr(name, addr);
    if (namePos < companiesByNameAddr.size()) {
      if (compareNameAddr(companiesByNameAddr[namePos]->name,
                          companiesByNameAddr[namePos]->addr,
                          name,
                          addr) == 0) {
          return false;
      }
    }



Company * newComp = new Company;
newComp->taxID = taxID;
newComp->name = name;
newComp->addr = addr;
newComp->income = 0;

companiesByTaxID.insert(companiesByTaxID.begin() + taxPos, newComp);
companiesByNameAddr.insert(companiesByNameAddr.begin() + namePos, newComp);

return true;

}

bool CVATRegister::cancelCompany(const std::string & taxID) {
    size_t taxPos = lowerBoundByTaxID(taxID);

    if (taxPos >= companiesByTaxID.size() || companiesByTaxID[taxPos]->taxID != taxID) {
        return false;
    }

    Company * victim = companiesByTaxID[taxPos];

    size_t namePos = lowerBoundByNameAddr(victim->name, victim->addr);

    companiesByTaxID.erase(companiesByTaxID.begin() + taxPos);
    companiesByNameAddr.erase(companiesByNameAddr.begin() + namePos);

    delete victim;
    return true;
}

bool CVATRegister::cancelCompany(const std::string & name, const std::string & addr) {
    size_t namePos = lowerBoundByNameAddr(name, addr);

    if (namePos >= companiesByNameAddr.size() ||
        compareNameAddr(companiesByNameAddr[namePos]->name,
                        companiesByNameAddr[namePos]->addr,
                        name,
                        addr) != 0) {
        return false;
    }

    Company * victim = companiesByNameAddr[namePos];

    size_t taxPos = lowerBoundByTaxID(victim->taxID);

    companiesByNameAddr.erase(companiesByNameAddr.begin() + namePos);
    companiesByTaxID.erase(companiesByTaxID.begin() + taxPos);

    delete victim;
    return true;
}

bool CVATRegister::invoice ( const std::string & taxID, unsigned int amount ) {
    size_t taxPos = lowerBoundByTaxID(taxID);
    if (taxPos >= companiesByTaxID.size() || companiesByTaxID[taxPos]->taxID != taxID)
        return false;
    companiesByTaxID[taxPos]->income += amount;
    allInvoices.push_back(amount);
    return true;
}

bool CVATRegister::invoice ( const std::string & name, const std::string & addr, unsigned int amount ) {
    size_t namePos = lowerBoundByNameAddr(name, addr);
    if (namePos >= companiesByNameAddr.size() ||
        compareNameAddr(companiesByNameAddr[namePos]->name,
                        companiesByNameAddr[namePos]->addr,
                        name,
                        addr) != 0) {
        return false;
    }

    companiesByNameAddr[namePos]->income += amount;
    allInvoices.push_back(amount);
    return true;
}

bool CVATRegister::auditCompany ( const std::string & taxID, unsigned int & sumIncome ) const {
    size_t taxPos = lowerBoundByTaxID(taxID);
    if (taxPos >= companiesByTaxID.size() || companiesByTaxID[taxPos]->taxID != taxID) {
        return false;
    }
    sumIncome = companiesByTaxID[taxPos]->income;
    return true;
}

bool CVATRegister::auditCompany ( const std::string & name, const std::string & addr, unsigned int & sumIncome ) const{
    size_t namePos = lowerBoundByNameAddr(name, addr);
    if (namePos >= companiesByNameAddr.size() ||
        compareNameAddr(companiesByNameAddr[namePos]->name,
                        companiesByNameAddr[namePos]->addr,
                        name,
                        addr) != 0) {
        return false;
    }
    sumIncome = companiesByNameAddr[namePos]->income;
    return true;
}

unsigned int CVATRegister::medianInvoice() const {
    if (allInvoices.empty())
        return 0;

    std::vector<unsigned int> tmp = allInvoices;
    std::sort(tmp.begin(), tmp.end());

    return tmp[tmp.size() / 2];
}

bool CVATRegister::firstCompany(std::string & name, std::string & addr) const {
    if (companiesByNameAddr.empty())
        return false;

    name = companiesByNameAddr[0]->name;
    addr = companiesByNameAddr[0]->addr;
    return true;
}

bool CVATRegister::nextCompany ( std::string & name, std::string & addr ) const {
    size_t namePos = lowerBoundByNameAddr(name, addr);
    if (namePos >= companiesByNameAddr.size() ||
        compareNameAddr(companiesByNameAddr[namePos]->name,
                        companiesByNameAddr[namePos]->addr,
                        name,
                        addr) != 0) {
        return false;
    }    
    
    if (namePos + 1 >= companiesByNameAddr.size()) {
    return false;
    }
    
    name = companiesByNameAddr[namePos + 1]->name;
    addr = companiesByNameAddr[namePos + 1]->addr;
    return true;
}


#ifndef __PROGTEST__
int main()
{
  std::string name, addr;
  unsigned int sumIncome;

  CVATRegister b1;
  assert ( b1 . newCompany ( "ACME", "Thakurova", "666/666" ) );
  assert ( b1 . newCompany ( "ACME", "Kolejni", "666/666/666" ) );
  assert ( b1 . newCompany ( "Dummy", "Thakurova", "123456" ) );
  assert ( b1 . invoice ( "666/666", 2000 ) );
  assert ( b1 . medianInvoice () == 2000 );
  assert ( b1 . invoice ( "666/666/666", 3000 ) );
  assert ( b1 . medianInvoice () == 3000 );
  assert ( b1 . invoice ( "123456", 4000 ) );
  assert ( b1 . medianInvoice () == 3000 );
  assert ( b1 . invoice ( "aCmE", "Kolejni", 5000 ) );
  assert ( b1 . medianInvoice () == 4000 );
  assert ( b1 . auditCompany ( "ACME", "Kolejni", sumIncome ) && sumIncome == 8000 );
  assert ( b1 . auditCompany ( "123456", sumIncome ) && sumIncome == 4000 );
  assert ( b1 . firstCompany ( name, addr ) && name == "ACME" && addr == "Kolejni" );
  assert ( b1 . nextCompany ( name, addr ) && name == "ACME" && addr == "Thakurova" );
  assert ( b1 . nextCompany ( name, addr ) && name == "Dummy" && addr == "Thakurova" );
  assert ( ! b1 . nextCompany ( name, addr ) );
  assert ( b1 . cancelCompany ( "ACME", "KoLeJnI" ) );
  assert ( b1 . medianInvoice () == 4000 );
  assert ( b1 . cancelCompany ( "666/666" ) );
  assert ( b1 . medianInvoice () == 4000 );
  assert ( b1 . invoice ( "123456", 100 ) );
  assert ( b1 . medianInvoice () == 3000 );
  assert ( b1 . invoice ( "123456", 300 ) );
  assert ( b1 . medianInvoice () == 3000 );
  assert ( b1 . invoice ( "123456", 200 ) );
  assert ( b1 . medianInvoice () == 2000 );
  assert ( b1 . invoice ( "123456", 230 ) );
  assert ( b1 . medianInvoice () == 2000 );
  assert ( b1 . invoice ( "123456", 830 ) );
  assert ( b1 . medianInvoice () == 830 );
  assert ( b1 . invoice ( "123456", 1830 ) );
  assert ( b1 . medianInvoice () == 1830 );
  assert ( b1 . invoice ( "123456", 2830 ) );
  assert ( b1 . medianInvoice () == 1830 );
  assert ( b1 . invoice ( "123456", 2830 ) );
  assert ( b1 . medianInvoice () == 2000 );
  assert ( b1 . invoice ( "123456", 3200 ) );
  assert ( b1 . medianInvoice () == 2000 );
  assert ( b1 . firstCompany ( name, addr ) && name == "Dummy" && addr == "Thakurova" );
  assert ( ! b1 . nextCompany ( name, addr ) );
  assert ( b1 . cancelCompany ( "123456" ) );
  assert ( ! b1 . firstCompany ( name, addr ) );

  CVATRegister b2;
  assert ( b2 . newCompany ( "ACME", "Kolejni", "abcdef" ) );
  assert ( b2 . newCompany ( "Dummy", "Kolejni", "123456" ) );
  assert ( ! b2 . newCompany ( "AcMe", "kOlEjNi", "1234" ) );
  assert ( b2 . newCompany ( "Dummy", "Thakurova", "ABCDEF" ) );
  assert ( b2 . medianInvoice () == 0 );
  assert ( b2 . invoice ( "ABCDEF", 1000 ) );
  assert ( b2 . medianInvoice () == 1000 );
  assert ( b2 . invoice ( "abcdef", 2000 ) );
  assert ( b2 . medianInvoice () == 2000 );
  assert ( b2 . invoice ( "aCMe", "kOlEjNi", 3000 ) );
  assert ( b2 . medianInvoice () == 2000 );
  assert ( ! b2 . invoice ( "1234567", 100 ) );
  assert ( ! b2 . invoice ( "ACE", "Kolejni", 100 ) );
  assert ( ! b2 . invoice ( "ACME", "Thakurova", 100 ) );
  assert ( ! b2 . auditCompany ( "1234567", sumIncome ) );
  assert ( ! b2 . auditCompany ( "ACE", "Kolejni", sumIncome ) );
  assert ( ! b2 . auditCompany ( "ACME", "Thakurova", sumIncome ) );
  assert ( ! b2 . cancelCompany ( "1234567" ) );
  assert ( ! b2 . cancelCompany ( "ACE", "Kolejni" ) );
  assert ( ! b2 . cancelCompany ( "ACME", "Thakurova" ) );
  assert ( b2 . cancelCompany ( "abcdef" ) );
  assert ( b2 . medianInvoice () == 2000 );
  assert ( ! b2 . cancelCompany ( "abcdef" ) );
  assert ( b2 . newCompany ( "ACME", "Kolejni", "abcdef" ) );
  assert ( b2 . cancelCompany ( "ACME", "Kolejni" ) );
  assert ( ! b2 . cancelCompany ( "ACME", "Kolejni" ) );

  return EXIT_SUCCESS;
}
#endif /* __PROGTEST__ */
