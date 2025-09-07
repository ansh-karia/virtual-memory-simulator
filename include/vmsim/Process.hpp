// Filename: Process.hpp

#pragma once

#include "Constants.hpp"

namespace vmsim
{

class Process
{
public:
    enum class PageTableField : int
    {
        Translation,
        Valid,
        Dirty,
        References,
        LastUsed
    };

    Process(int passedProcessNum);
    bool operator<(Process obj) const;
    int GetProcessNumber();
    int GetPageTableInfo(unsigned int vpn, PageTableField field) const;
    void SetPageTableInfo(unsigned int vpn, PageTableField field, int val);

private:
    struct PageTableEntry
    {
        int translation{0};
        bool valid{false};
        bool dirty{false};
        int references{0};
        int lastUsed{INPUT_FILE_MAX_LINES};
    };

    int processNumber;
    PageTableEntry pageTable[PAGE_TABLE_NUM_OF_ENTRIES];
};

} // namespace vmsim