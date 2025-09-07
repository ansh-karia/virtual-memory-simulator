// Filename: CPU.hpp

#pragma once

#include <vector>

#include "Process.hpp"
#include "Constants.hpp"

namespace vmsim
{

class CPU
{
public:
    enum class MainMemoryField : int
    {
        ProcessNumber,
        VPN,
    };

    void CreateNewProcess(int processNumberJustReadFromInputFile);
    // takes 1 to MAX
    Process GetProcess(int numOfWantedProcess);
    void SetProcessPageTableInfo(int processNumber, unsigned int VPN, Process::PageTableField field, int val);
    int GetProcessPageTableInfo(int processNumber, unsigned int VPN, Process::PageTableField field);
    int GetProcessName(int processNumber);
    void SortVectorByProcessNumber();
     //1 to 4 if sorted 
    void PrintProcessVectorStartingFromFirstElement();
    //1 to return VPN, 0 to return offset, offset not used
    unsigned short returnVPNorOffset(unsigned short addressIn, bool VPNtoGet);
    bool IsThereAFreePage();
    int GetFirstFreePageNumber();
    int ReplaceFIFO();
    int ReplaceRandom(int s);
    int ReplaceLRU();
    void SetMainMemory(int PPN, MainMemoryField field, int val);
    void ResetReferenceBits();
    int ReplaceMostOccupyingV1(int currentProccessNumber);
    int MostOccupyingProcess(int processException);
    int ReplacePER();
    // Performance optimization of ReplaceMostOccupyingV1 with much more code to eventually get 1 less page fault and 6 less disk references
    int ReplaceMostOccupyingV2(int currentProccessNumber);

private:
    static constexpr std::size_t PHYSICAL_MEMORY_SIZE_KB = 16;
    static constexpr std::size_t PHYSICAL_MEMORY_SIZE_BYTES = kbToBytes(PHYSICAL_MEMORY_SIZE_KB);
    static constexpr std::size_t NUM_OF_ADDRESSABLE_PHYSICAL_PAGES = PHYSICAL_MEMORY_SIZE_BYTES / PAGE_SIZE_BYTES;

    struct MainMemoryEntry
    {
        int processNumber{0}; // 0 means empty, else processNumber occupying this address
        int VPN{0};
    };

    std::vector<Process> process;
    int numOfProcessesInTheSystem;
    MainMemoryEntry mainMemory[NUM_OF_ADDRESSABLE_PHYSICAL_PAGES]; // rows = 32 pages, each page 512 bytes 2^9 to address it. col = ProcessNumber (0 if empty) + VPN
    int oldestPtr_FIFO = 0;
};

} // namespace vmsim