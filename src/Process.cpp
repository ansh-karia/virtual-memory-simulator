/**
 * Process Implementation - Page Table Management
 * 
 * Implements the Process class with page table operations and memory management
 */

#include "vmsim/Process.hpp"
#include <iostream>

namespace vmsim
{

Process::Process(int passedProcessNum)
{
    processNumber = passedProcessNum;
}

bool Process::operator<(Process obj) const {
    return (processNumber < obj.processNumber);
}

int Process::GetProcessNumber()
{
    return processNumber;
}

int Process::GetPageTableInfo(unsigned int vpn, PageTableField field) const
{
    if (vpn >= PAGE_TABLE_NUM_OF_ENTRIES)
    {
        std::cerr << vpn << " is not a valid VPN, please enter VPN value between 0 and " << PAGE_TABLE_NUM_OF_ENTRIES - 1;
        return -1;
    }

    const auto& entry = pageTable[vpn];

    switch (field)
    {
        case PageTableField::Translation: 
            return entry.translation;
        case PageTableField::Valid:       
            return static_cast<int>(entry.valid);
        case PageTableField::Dirty:       
            return static_cast<int>(entry.dirty);
        case PageTableField::References:   
            return entry.references;
        case PageTableField::LastUsed:    
            return entry.lastUsed;
    }

    return -1; // Should never reach here
}

void Process::SetPageTableInfo(unsigned int vpn, PageTableField field, int val)
{
    if (vpn >= PAGE_TABLE_NUM_OF_ENTRIES)
    {
        std::cerr << vpn << " is not a valid VPN, please enter VPN value between 0 and " << PAGE_TABLE_NUM_OF_ENTRIES - 1;
        return;
    }

    auto& entry = pageTable[vpn];

    switch (field)
    {
        case PageTableField::Translation: 
            entry.translation = val; 
            break;
        case PageTableField::Valid:       
            entry.valid = static_cast<bool>(val); 
            break;
        case PageTableField::Dirty:       
            entry.dirty = static_cast<bool>(val); 
            break;
        case PageTableField::References:   
            entry.references = val; 
            break;
        case PageTableField::LastUsed:    
            entry.lastUsed = val; 
            break;
    }
}

} // namespace vmsim