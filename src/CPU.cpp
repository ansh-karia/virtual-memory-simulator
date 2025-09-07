/**
 * CPU Implementation - Virtual Memory Management
 * 
 * Implements the CPU class with page replacement algorithms and memory management
 */

#include <iostream>
#include <algorithm>
#include <cstdlib>
#include <ctime>
#include "../include/vmsim/CPU.hpp"

namespace vmsim
{

enum class MainMemoryField : int
{
    ProcessNumber,
    VPN,
};

void CPU::CreateNewProcess(int processNumberJustReadFromInputFile)
{
    numOfProcessesInTheSystem++;
    Process newProcess(processNumberJustReadFromInputFile);
    process.push_back(newProcess);
}

Process CPU::GetProcess(int numOfWantedProcess)
{
    if ((numOfWantedProcess > numOfProcessesInTheSystem) || (numOfWantedProcess == 0)) {
        std::cerr << "Please enter a valid process number from 1 to " << numOfProcessesInTheSystem;
        return Process{0};
    }
    
    for (int k = 1; k <= numOfProcessesInTheSystem; k++) {
        if (process[k - 1].GetProcessNumber() == numOfWantedProcess)
            return process[k - 1];
    }

    std::cout << "Process: " << numOfWantedProcess << " doesn't exist in the system" << std::endl;
    std::cout << "Available processes: ";
    for (int j = 1; j <= numOfProcessesInTheSystem; j++) {
        std::cout << process[j - 1].GetProcessNumber() << " ";
    }
    std::cout << std::endl;
    return Process{0};
}

void CPU::SetProcessPageTableInfo(int processNumber, unsigned int VPN, Process::PageTableField field, int val)
{
    for (int k = 1; k <= numOfProcessesInTheSystem; k++)
    {
        if (process[k - 1].GetProcessNumber() == processNumber) //only 1 and 3 could be in the system
        {
            process[k - 1].SetPageTableInfo(VPN, field, val); //1 would be process[0], 3 would be process[1]
        }
    }
}

int CPU::GetProcessPageTableInfo(int processNumber, unsigned int VPN, Process::PageTableField field)
{
    for (int k = 1; k <= numOfProcessesInTheSystem; k++)
    {
        if (process[k - 1].GetProcessNumber() == processNumber) //only 1 and 3 could be in the system
        {
            return process[k - 1].GetPageTableInfo(VPN, field); //1 would be process[0], 3 would be process[1]
        }
    }

    return -1; // should never be reached
}

int CPU::GetProcessName(int processNumber)
{
    for (int k = 1; k <= numOfProcessesInTheSystem; k++)
    {
        if (process[k - 1].GetProcessNumber() == processNumber) //only 1 and 3 could be in the system
        {
            return process[k - 1].GetProcessNumber(); //1 would be process[0], 3 would be process[1]
        }
    }

    return -1; // should never be reached
}


void CPU::SortVectorByProcessNumber() //sort was overwritten in Process class, ascending order
{
    std::sort(process.begin(), process.end()); //sorted every time a new process is added to the system
}

void CPU::PrintProcessVectorStartingFromFirstElement()  //1 to 4 if sorted 
{
    for (int i = 1; i <= numOfProcessesInTheSystem; i++)
        std::cout << "Process number: " << process[i - 1].GetProcessNumber() << " ";
}


unsigned short CPU::returnVPNorOffset(unsigned short addressIn, bool VPNtoGet) //1 to return VPN, 0 to return offset, offset not needed
{
    unsigned short vpn; //used for PTE, PTE -> Main Memory
    unsigned short offset; //used for within Main Memory, not used in this assignment

    vpn = addressIn >> 9; //upper 7 bits, or addressIn/512
    offset = addressIn & 0b0000000111111111;

    if (VPNtoGet)
        return vpn;
    else return offset;
}


bool CPU::IsThereAFreePage()
{
    bool x = false;
    for (size_t i = 0; i < NUM_OF_ADDRESSABLE_PHYSICAL_PAGES; i++)
    {
        if (mainMemory[i].processNumber == 0)
            x = true;
    }
    return x;
}

int CPU::GetFirstFreePageNumber()
{
    for (size_t i = 0; i < NUM_OF_ADDRESSABLE_PHYSICAL_PAGES; i++)
    {
        if (mainMemory[i].processNumber == 0)
            return i;
    }

    return -1; // should never be reached
}

int CPU::ReplaceFIFO()
{
    int pageToBeReplaced = oldestPtr_FIFO;

    oldestPtr_FIFO = (oldestPtr_FIFO + 1) % NUM_OF_ADDRESSABLE_PHYSICAL_PAGES;

    return pageToBeReplaced;
}

int CPU::ReplaceRandom(int s) //s = (loop count - page faults) for more randomness as those values will drift from each other unpredictibly 
{
    int pageToBeReplaced;

    srand(std::time(0) + s);
    pageToBeReplaced = rand() % NUM_OF_ADDRESSABLE_PHYSICAL_PAGES;

    return pageToBeReplaced;
}

int CPU::ReplaceLRU()
{
    int pageToBeReplaced = 0;
    bool pageToBeReplacedDirtyBit = false;
    int min = INPUT_FILE_MAX_LINES;

    for (int i = 1; i <= numOfProcessesInTheSystem; i++) //check all processes in the system
    {
        for (size_t v = 0; v < PAGE_TABLE_NUM_OF_ENTRIES; v++) //v for vpn, check all VPN entries for all processes
        {                                        //(VPN, field) fields(translation,V,D,R,MRU)

            if (process[i - 1].GetPageTableInfo(v, Process::PageTableField::LastUsed) == min) // if equal
            {
                if (!(pageToBeReplacedDirtyBit ^ process[i - 1].GetPageTableInfo(v, Process::PageTableField::Dirty))) //both or neither dirty (xor)
                {   //replace lower numbered page
                    if (pageToBeReplaced > process[i - 1].GetPageTableInfo(v, Process::PageTableField::Translation))
                    {
                        pageToBeReplaced = process[i - 1].GetPageTableInfo(v, Process::PageTableField::Translation); //else pageToBeReplaced remains
                        min = process[i - 1].GetPageTableInfo(v, Process::PageTableField::LastUsed);
                        pageToBeReplacedDirtyBit = process[i - 1].GetPageTableInfo(v, Process::PageTableField::Dirty);
                    }
                }

                else //only one dirty
                {
                    if (process[i - 1].GetPageTableInfo(v, Process::PageTableField::Dirty))
                    {
                        pageToBeReplaced = process[i - 1].GetPageTableInfo(v, Process::PageTableField::Translation); //else pageToBeReplaced remains
                        min = process[i - 1].GetPageTableInfo(v, Process::PageTableField::LastUsed);
                        pageToBeReplacedDirtyBit = process[i - 1].GetPageTableInfo(v, Process::PageTableField::Dirty);
                    }
                }
            }

            else //MRU not equal
                if (process[i - 1].GetPageTableInfo(v, Process::PageTableField::LastUsed) < min) //4 is option to access most recently referenced time. I want least recently used = lowest time stamp. all processes' PTEs' most recently used slot initialized at 1001, above the current min to not be set as the min if it hasn't been used. this is also cleared automatically since all process' constructors take a current index as input and sets a PTE's mosct recently used field
                {
                    if (process[i - 1].GetPageTableInfo(v, Process::PageTableField::Valid) == 1) //if valid, it is currently in memory
                    {
                        pageToBeReplaced = process[i - 1].GetPageTableInfo(v, Process::PageTableField::Translation); //get the PTE -> PPN
                        min = process[i - 1].GetPageTableInfo(v, Process::PageTableField::LastUsed);
                        pageToBeReplacedDirtyBit = process[i - 1].GetPageTableInfo(v, Process::PageTableField::Dirty);
                    }
                }

        }

    }
    std::cout << "******" << pageToBeReplaced << " " << min << "******";
    return pageToBeReplaced;
}

void CPU::SetMainMemory(int PPN, MainMemoryField field, int val)
{
    auto& entry = field == MainMemoryField::ProcessNumber ? mainMemory[PPN].processNumber :  mainMemory[PPN].VPN;
    entry = val;
}

void CPU::ResetReferenceBits()
{
    for (int i = 1; i <= numOfProcessesInTheSystem; i++)
    {
        for (size_t v = 0; v < PAGE_TABLE_NUM_OF_ENTRIES; v++) //v dor vpn, 7 bits 2^7
        {
            process[i - 1].SetPageTableInfo(v, Process::PageTableField::References, 0); // if ReferenceBit > 0 then True
        }
    }
}

int CPU::ReplaceMostOccupyingV1(int currentProccessNumber)
{
    int max = INPUT_FILE_MAX_LINES;
    int pageToBeReplaced = 0;
    int mostOccupyingProcessNumber;
    mostOccupyingProcessNumber = MostOccupyingProcess(currentProccessNumber); //except this process

    for (size_t v = 0; v < PAGE_TABLE_NUM_OF_ENTRIES; v++)
    {
        if (GetProcessPageTableInfo(mostOccupyingProcessNumber, v, Process::PageTableField::Valid))
        {
            if (GetProcessPageTableInfo(mostOccupyingProcessNumber, v, Process::PageTableField::References) < max) //LFU
            {
                pageToBeReplaced = GetProcessPageTableInfo(mostOccupyingProcessNumber, v, Process::PageTableField::Translation);
                max = GetProcessPageTableInfo(mostOccupyingProcessNumber, v, Process::PageTableField::References);
            }
        }
    }
    std::cout << " MOP:" << mostOccupyingProcessNumber << " " << "TBR:" << pageToBeReplaced;
    return pageToBeReplaced;
}

int CPU::MostOccupyingProcess(int processException)
{
    int mostOccupyingProcessNumber;

    int max = 0;
    size_t SIZE = numOfProcessesInTheSystem + 1;
    int* processCount = new int[SIZE];

    int processInThisLocation;

    for (size_t i = 0; i < SIZE; i++) //0 unused, 1 to 4
    {
        processCount[i] = 0;
    }

    for (size_t i = 0; i < NUM_OF_ADDRESSABLE_PHYSICAL_PAGES; i++)
    {
        if ((mainMemory[i].processNumber != 0) && (mainMemory[i].processNumber != processException))
        {
            processInThisLocation = mainMemory[i].processNumber;
            processCount[processInThisLocation]++; //0empty, max = max+1 proces 1, process 2, ... up to process[5] if processes in system are 5
        }
    }

    for (size_t j = 1; j < SIZE; j++)
    {
        if (processCount[j] > max)  //j is process number
        {
            mostOccupyingProcessNumber = j;
            max = processCount[j];
        }
    }
    delete[] processCount;
    if (max > 0)
        return mostOccupyingProcessNumber;
    else
        return processException;
}


int CPU::ReplacePER()
{
    int numOfProcessOccupyingThisSlot;
    int VPN;

    for (size_t i = 0; i < NUM_OF_ADDRESSABLE_PHYSICAL_PAGES; i++) //there's no free page
    {
        numOfProcessOccupyingThisSlot = mainMemory[i].processNumber;

        VPN = mainMemory[i].VPN;

        //std::cout << "Slot:" << i << " occupied by P#" << numOfProcessOccupyingThisSlot << " VPN:" << VPN <<
            //  " PTE: " << GetProcessPageTableInfo(numOfProcessOccupyingThisSlot, VPN, Process::PageTableField::Translation) << " V:" << GetProcessPageTableInfo(numOfProcessOccupyingThisSlot, VPN, Process::PageTableField::Valid)
            //<< " D:" << GetProcessPageTableInfo(numOfProcessOccupyingThisSlot, VPN, Process::PageTableField::Dirty) << " R:" << GetProcessPageTableInfo(numOfProcessOccupyingThisSlot, VPN, Process::PageTableField::References) << " ";

        if ((GetProcessPageTableInfo(numOfProcessOccupyingThisSlot, VPN, Process::PageTableField::References) == 0)    //option 3 for reference bit
            && !GetProcessPageTableInfo(numOfProcessOccupyingThisSlot, VPN, Process::PageTableField::Dirty)) //option 2 for dirty bit
            return i; //return translation -> PPN
    }

    for (size_t i = 0; i < NUM_OF_ADDRESSABLE_PHYSICAL_PAGES; i++) //there's no free page
    {
        numOfProcessOccupyingThisSlot = mainMemory[i].processNumber;

        VPN = mainMemory[i].VPN;

        if ((GetProcessPageTableInfo(numOfProcessOccupyingThisSlot, VPN, Process::PageTableField::References) == 0)   //option 1 for valid, should be valid since in memory
            && GetProcessPageTableInfo(numOfProcessOccupyingThisSlot, VPN, Process::PageTableField::Dirty))
            return i;
    }

    for (size_t i = 0; i < NUM_OF_ADDRESSABLE_PHYSICAL_PAGES; i++) //there's no free page
    {
        numOfProcessOccupyingThisSlot = mainMemory[i].processNumber;

        VPN = mainMemory[i].VPN;

        if ((GetProcessPageTableInfo(numOfProcessOccupyingThisSlot, VPN, Process::PageTableField::References) > 0)   //reference bit treated as bool since it
            && !GetProcessPageTableInfo(numOfProcessOccupyingThisSlot, VPN, Process::PageTableField::Dirty)) //increments for every reference
            return i;
    }

    for (size_t i = 0; i < NUM_OF_ADDRESSABLE_PHYSICAL_PAGES; i++) //there's no free page
    {
        numOfProcessOccupyingThisSlot = mainMemory[i].processNumber;

        VPN = mainMemory[i].VPN;

        if ((GetProcessPageTableInfo(numOfProcessOccupyingThisSlot, VPN, Process::PageTableField::References) > 0)   //reference bit treated as bool since it
            && GetProcessPageTableInfo(numOfProcessOccupyingThisSlot, VPN, Process::PageTableField::Dirty)) //increments for every reference
            return i; //retruns PPN to be replaced
    }
    return 0;
}

int CPU::ReplaceMostOccupyingV2(int currentProccessNumber)
{
    int max = INPUT_FILE_MAX_LINES;

    int pageToBeReplaced = 0;

    int mostOccupyingProcessNumber;

    mostOccupyingProcessNumber = MostOccupyingProcess(currentProccessNumber); //except this process

    int flag = 0;

        for (size_t v = 0; v < PAGE_TABLE_NUM_OF_ENTRIES; v++)
        {
            if (GetProcessPageTableInfo(mostOccupyingProcessNumber, v, Process::PageTableField::Valid))
            {
                if (!GetProcessPageTableInfo(mostOccupyingProcessNumber, v, Process::PageTableField::Dirty))
                {
                    if (GetProcessPageTableInfo(mostOccupyingProcessNumber, v, Process::PageTableField::References) < max) //LFU
                    {
                        pageToBeReplaced = GetProcessPageTableInfo(mostOccupyingProcessNumber, v, Process::PageTableField::Translation);
                        max = GetProcessPageTableInfo(mostOccupyingProcessNumber, v, Process::PageTableField::References);
                        flag = 1;
                    }
                }
            }
        }
    

    if (flag == 1) return pageToBeReplaced;

    else
    {
        for (int i = 1; i <= numOfProcessesInTheSystem; i++) //not most occupied
        {
            if (GetProcessName(currentProccessNumber) != i) //GetProcessName returns process number/ID
            {
                for (size_t v = 0; v < PAGE_TABLE_NUM_OF_ENTRIES; v++)
                {
                    if (GetProcessPageTableInfo(i, v, Process::PageTableField::Valid))
                    {
                        if (GetProcessPageTableInfo(i, v, Process::PageTableField::Dirty) == 0) //clean, any clean page in memory other than current process'
                        {
                            if (GetProcessPageTableInfo(i, v, Process::PageTableField::References) < max) //LFU,option 3 for how many references
                            {
                                pageToBeReplaced = GetProcessPageTableInfo(i, v, Process::PageTableField::Translation);
                                max = GetProcessPageTableInfo(i, v, Process::PageTableField::References);
                                flag = 1;
                            }
                        }
                    }
                }
            }
        }
    }

    if (flag == 1) return pageToBeReplaced;
    else
    {
        for (int i = 1; i <= numOfProcessesInTheSystem; i++) //THIS IS REDUNDANT
        {
            if (GetProcessName(currentProccessNumber) != i)
            {
                for (size_t v = 0; v < PAGE_TABLE_NUM_OF_ENTRIES; v++)
                {
                    if (GetProcessPageTableInfo(i, v, Process::PageTableField::Valid))
                    {
                        if (!GetProcessPageTableInfo(i,v,Process::PageTableField::Dirty)) //if (GetProcessPageTableInfo(i, v, Process::PageTableField::References) < max) //LFU
                        {
                            pageToBeReplaced = GetProcessPageTableInfo(i, v, Process::PageTableField::Translation);
                            max = GetProcessPageTableInfo(i, v, Process::PageTableField::References);
                            flag = 1;
                        }
                    }
                }
            }
        }
    }
        
    ///before this was only clean
    if (flag == 1) return pageToBeReplaced;
    //first attempt at non clean
    else
    {
        for (int i = 1; i <= numOfProcessesInTheSystem; i++)
        {
            for (size_t v = 0; v < PAGE_TABLE_NUM_OF_ENTRIES; v++)
            {
                if (GetProcessPageTableInfo(mostOccupyingProcessNumber, v, Process::PageTableField::Valid))
                {
                    
                        if (GetProcessPageTableInfo(mostOccupyingProcessNumber, v, Process::PageTableField::References) < max) //LFU
                        {
                            pageToBeReplaced = GetProcessPageTableInfo(mostOccupyingProcessNumber, v, Process::PageTableField::Translation);
                            max = GetProcessPageTableInfo(mostOccupyingProcessNumber, v, Process::PageTableField::References);
                            flag = 1;
                        }
                }
            }
        }
    }
    if (flag == 1) return pageToBeReplaced;
    else
    {
        for (int i = 1; i <= numOfProcessesInTheSystem; i++)
        {
            if (GetProcessName(currentProccessNumber) != i)
            {
                for (size_t v = 0; v < PAGE_TABLE_NUM_OF_ENTRIES; v++)
                {
                    if (GetProcessPageTableInfo(i, v, Process::PageTableField::Valid))
                    {
                        if (GetProcessPageTableInfo(i, v, Process::PageTableField::References) < max) //LFU
                        {
                            pageToBeReplaced = GetProcessPageTableInfo(i, v, Process::PageTableField::Translation);
                            max = GetProcessPageTableInfo(i, v, Process::PageTableField::References);
                            flag = 1;
                        }
                    }
                }
            }
        }
    }
    if (flag == 1) return pageToBeReplaced;
    else
    {
        for (size_t v = 0; v < PAGE_TABLE_NUM_OF_ENTRIES; v++)
        {
            if (GetProcessPageTableInfo(currentProccessNumber, v, Process::PageTableField::Valid))
            {
                if (GetProcessPageTableInfo(currentProccessNumber, v, Process::PageTableField::References) < max) //LFU
                {
                    pageToBeReplaced = GetProcessPageTableInfo(currentProccessNumber, v, Process::PageTableField::Translation);
                    max = GetProcessPageTableInfo(currentProccessNumber, v, Process::PageTableField::References);
                    flag = 1;
                }
            }
        }
    }

    return pageToBeReplaced;
}

} // namespace vmsim