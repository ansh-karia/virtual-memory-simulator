/**
 * Virtual Memory Simulator - Automated Benchmarking System
 * 
 * This simulator implements a paged virtual memory system with multiple
 * page replacement algorithms and automated benchmarking capabilities.
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include <sys/stat.h>  // For mkdir on Unix-like systems
#include "../include/vmsim/CPU.hpp"

// Ensure results directory exists
void ensureResultsDirectory() {
#ifdef _WIN32
    system("if not exist data\\results mkdir data\\results");
#else
    system("mkdir -p data/results");
#endif
}

// Available page replacement policies
enum class Policy {
    MOST_OCCUPYING_V2,  // Custom LFU-style algorithm (best performance)
    MOST_OCCUPYING_V1,  // Original most occupying algorithm
    LRU,                // Least Recently Used
    RANDOM,             // Random page selection
    FIFO,               // First In, First Out
    PER                 // Periodic Reference Reset
};

// Convert policy enum to string for output
std::string getPolicyName(Policy policy) {
    switch (policy) {
        case Policy::MOST_OCCUPYING_V2: return "MostOccupyingV2";
        case Policy::MOST_OCCUPYING_V1: return "MostOccupyingV1";
        case Policy::LRU: return "LRU";
        case Policy::RANDOM: return "Random";
        case Policy::FIFO: return "FIFO";
        case Policy::PER: return "PER";
        default: return "Unknown";
    }
}

/**
 * Run virtual memory simulation with specified replacement policy
 * @param inputFile Path to memory trace file
 * @param policy Page replacement policy to use
 * @param resultsFile Output stream for CSV results
 */
void runSimulation(const std::string& inputFile, Policy policy, std::ofstream& resultsFile) {
    using namespace vmsim;
    
    CPU myCPU;
    int numOfProcessesInTheSystem = 0;
    int pageFault = 0;
    int diskReferences = 0;
    int dirtyBitWrite = 0;
    
    // Variables for processing memory references
    int processNumberJustReadFromInputFile;
    unsigned short memoryReferenceAddress;
    char status;
    bool write;
    int VPN, PPN;  // Virtual Page Number, Physical Page Number
    std::string readLine;
    
    std::ifstream inputFileStream(inputFile);
    int loop = 0;
    const int RESET_PERIOD = 200;  // For PER algorithm reference bit reset
    
    while (!inputFileStream.eof()) {
        loop++;
        getline(inputFileStream, readLine);
        std::stringstream CPUStream(readLine);
        
        CPUStream >> processNumberJustReadFromInputFile;
        CPUStream >> memoryReferenceAddress;
        CPUStream >> status;
        
        if (status == 'W')
            write = true;
        else
            write = false;
        
        VPN = myCPU.returnVPNorOffset(memoryReferenceAddress, 1);
        
        // Create new process if needed
        if (processNumberJustReadFromInputFile > numOfProcessesInTheSystem) {
            numOfProcessesInTheSystem++;
            myCPU.CreateNewProcess(processNumberJustReadFromInputFile);
            myCPU.SortVectorByProcessNumber();
            myCPU.SetProcessPageTableInfo(processNumberJustReadFromInputFile, VPN, Process::PageTableField::LastUsed, loop);
        }
        
        // Check if page is in memory (page fault handling)
        if (!myCPU.GetProcessPageTableInfo(processNumberJustReadFromInputFile, VPN, Process::PageTableField::Valid)) {
            pageFault++;
            diskReferences++;
            
            // Find physical page for mapping
            if (myCPU.IsThereAFreePage()) {
                PPN = myCPU.GetFirstFreePageNumber();
            } else {
                // Use specified replacement policy to select victim page
                switch (policy) {
                    case Policy::MOST_OCCUPYING_V2:
                        PPN = myCPU.ReplaceMostOccupyingV2(processNumberJustReadFromInputFile);
                        break;
                    case Policy::MOST_OCCUPYING_V1:
                        PPN = myCPU.ReplaceMostOccupyingV1(processNumberJustReadFromInputFile);
                        break;
                    case Policy::LRU:
                        PPN = myCPU.ReplaceLRU();
                        break;
                    case Policy::RANDOM:
                        PPN = myCPU.ReplaceRandom(loop - pageFault);
                        break;
                    case Policy::FIFO:
                        PPN = myCPU.ReplaceFIFO();
                        break;
                    case Policy::PER:
                        PPN = myCPU.ReplacePER();
                        break;
                }
                
                // Handle page replacement logic
                for (int c = 1; c <= numOfProcessesInTheSystem; c++) {
                    for (size_t v = 0; v < PAGE_TABLE_NUM_OF_ENTRIES; v++) {
                        if (myCPU.GetProcessPageTableInfo(c, v, Process::PageTableField::Translation) == PPN) {
                            if (myCPU.GetProcessPageTableInfo(c, v, Process::PageTableField::Dirty) == 1) {
                                diskReferences++;
                                dirtyBitWrite++;
                                myCPU.SetProcessPageTableInfo(c, v, Process::PageTableField::Dirty, 0);
                            }
                            myCPU.SetProcessPageTableInfo(c, v, Process::PageTableField::References, 0);
                            myCPU.SetProcessPageTableInfo(c, v, Process::PageTableField::Valid, 0);
                        }
                    }
                }
            }
            
            // Map the page
            myCPU.SetMainMemory(PPN, CPU::MainMemoryField::ProcessNumber, processNumberJustReadFromInputFile);
            myCPU.SetMainMemory(PPN, CPU::MainMemoryField::VPN, VPN);
            myCPU.SetProcessPageTableInfo(processNumberJustReadFromInputFile, VPN, Process::PageTableField::Translation, PPN);
            myCPU.SetProcessPageTableInfo(processNumberJustReadFromInputFile, VPN, Process::PageTableField::Valid, 1);
            myCPU.SetProcessPageTableInfo(processNumberJustReadFromInputFile, VPN, Process::PageTableField::References,
                myCPU.GetProcessPageTableInfo(processNumberJustReadFromInputFile, VPN, Process::PageTableField::References) + 1);
            myCPU.SetProcessPageTableInfo(processNumberJustReadFromInputFile, VPN, Process::PageTableField::LastUsed, loop);
            
            if (write) {
                if (myCPU.GetProcessPageTableInfo(processNumberJustReadFromInputFile, VPN, Process::PageTableField::Dirty) == 0) {
                    myCPU.SetProcessPageTableInfo(processNumberJustReadFromInputFile, VPN, Process::PageTableField::Dirty, 1);
                }
            }
        } else {
            // Valid PTE, update reference info
            myCPU.SetProcessPageTableInfo(processNumberJustReadFromInputFile, VPN, Process::PageTableField::References,
                myCPU.GetProcessPageTableInfo(processNumberJustReadFromInputFile, VPN, Process::PageTableField::References) + 1);
            myCPU.SetProcessPageTableInfo(processNumberJustReadFromInputFile, VPN, Process::PageTableField::LastUsed, loop);
            
            if (write) {
                if (!myCPU.GetProcessPageTableInfo(processNumberJustReadFromInputFile, VPN, Process::PageTableField::Dirty)) {
                    myCPU.SetProcessPageTableInfo(processNumberJustReadFromInputFile, VPN, Process::PageTableField::Dirty, 1);
                }
            }
        }
        
        // PER algorithm reference bit reset
        if (policy == Policy::PER && loop % RESET_PERIOD == 0) {
            myCPU.ResetReferenceBits();
        }
    }
    
    inputFileStream.close();
    
    // Write results to file
    resultsFile << getPolicyName(policy) << "," << pageFault << "," << diskReferences << "," << dirtyBitWrite << std::endl;
    
    std::cout << "Policy: " << getPolicyName(policy) 
              << " | Page Faults: " << pageFault 
              << " | Disk References: " << diskReferences 
              << " | Dirty Writes: " << dirtyBitWrite << std::endl;
}

/**
 * Main function - Entry point for virtual memory simulator
 * Usage: vmsim <input_file> [policy_name]
 * If no policy specified, runs all policies for comprehensive benchmarking
 */
int main(int argc, char* argv[])
{
    if (argc < 2) {
        std::cout << "Usage: " << argv[0] << " <input_file> [policy_name]" << std::endl;
        std::cout << "Available policies: MostOccupyingV2, MostOccupyingV1, LRU, Random, FIFO, PER" << std::endl;
        std::cout << "If no policy specified, runs all policies for benchmarking" << std::endl;
        return 0;
    }
    
    std::string inputFile = argv[1];
    
    // Run single policy if specified
    if (argc >= 3) {
        std::string policyName = argv[2];
        Policy policy;
        
        // Parse policy name
        if (policyName == "MostOccupyingV2") policy = Policy::MOST_OCCUPYING_V2;
        else if (policyName == "MostOccupyingV1") policy = Policy::MOST_OCCUPYING_V1;
        else if (policyName == "LRU") policy = Policy::LRU;
        else if (policyName == "Random") policy = Policy::RANDOM;
        else if (policyName == "FIFO") policy = Policy::FIFO;
        else if (policyName == "PER") policy = Policy::PER;
        else {
            std::cout << "Invalid policy name. Available: MostOccupyingV2, MostOccupyingV1, LRU, Random, FIFO, PER" << std::endl;
            return 1;
        }
        
        ensureResultsDirectory();
        std::ofstream resultsFile("data/results/benchmark_results.csv", std::ios::app);
        runSimulation(inputFile, policy, resultsFile);
        resultsFile.close();
        return 0;
    }
    
    // Run all policies for benchmarking
    std::cout << "Running automated benchmarking for all policies..." << std::endl;
    
    // Extract filename without path for results file naming
    std::string filename = inputFile;
    size_t lastSlash = filename.find_last_of("/\\");
    if (lastSlash != std::string::npos) {
        filename = filename.substr(lastSlash + 1);
    }
    size_t lastDot = filename.find_last_of(".");
    if (lastDot != std::string::npos) {
        filename = filename.substr(0, lastDot);
    }
    
    ensureResultsDirectory();
    std::string resultsFile = "data/results/benchmark_results_" + filename + ".csv";
    std::ofstream outFile(resultsFile);
    outFile << "Policy,PageFaults,DiskReferences,DirtyWrites" << std::endl;
    
    // Run all policies
    Policy policies[] = {Policy::MOST_OCCUPYING_V2, Policy::MOST_OCCUPYING_V1, Policy::LRU, 
                        Policy::RANDOM, Policy::FIFO, Policy::PER};
    
    for (Policy policy : policies) {
        std::cout << "\nRunning " << getPolicyName(policy) << "..." << std::endl;
        runSimulation(inputFile, policy, outFile);
    }
    
    outFile.close();
    std::cout << "\nBenchmarking complete! Results saved to " << resultsFile << std::endl;
    return 0;
}