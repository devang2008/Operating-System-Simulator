#include <algorithm>
#include <fstream>
#include <iostream>
#include <string>
#include <cstdlib>

using namespace std;

// Process Control Block (PCB) structure
struct PCB
{
    int jobID, TTL, TLL;
    int TTC, LLC;
};

class OperatingSystem
{
private:
    fstream inputFile;
    ofstream outputFile;
    char memory[300][4], buffer[40], instructionRegister[4], registerFile[4];
    PCB processControlBlock;
    bool conditionCode;
    int instructionCounter;
    int systemInterrupt, programInterrupt, timerInterrupt;
    int pageTablePointer;
    int visitedPages[30];
    bool memoryOverflow;
    int realAddress, virtualAddress;
    bool terminate;
    int pageTableEntry;
    int pageFault;
    int pageNumber;
    int pageTableIndex;

    // Initialize system variables
    void initializeSystem()
    {
        fill(buffer, buffer + sizeof(buffer), '\0');
        fill(&memory[0][0], &memory[0][0] + sizeof(memory), '\0');
        for (int i = 0; i < 4; i++)
        {
            instructionRegister[i] = ' ';
            registerFile[i] = ' ';
        }

        conditionCode = true;
        instructionCounter = 0;
        systemInterrupt = programInterrupt = timerInterrupt = 0;

        processControlBlock.jobID = processControlBlock.TLL = processControlBlock.TTL = processControlBlock.TTC = processControlBlock.LLC = 0;
        pageTablePointer = pageTableEntry = pageNumber = -1;
        for (int i = 0; i < 30; i++)
        {
            visitedPages[i] = 0;
        }
        pageTableIndex = 0;
        terminate = false;
    }

    // Allocate a page frame
    int allocatePageFrame()
    {
        int pageNumber;
        bool check = true;
        while (check)
        {
            pageNumber = (rand() % 30);
            if (visitedPages[pageNumber] == 0)
            {
                visitedPages[pageNumber] = 1;
                check = false;
            }
        }

        return pageNumber;
    }

    // Handle memory overflow
    void handleMemoryOverflow()
    {
        if (timerInterrupt == 0 && systemInterrupt == 1)
        {
            readData();
        }
        else if (timerInterrupt == 0 && systemInterrupt == 2)
        {
            writeData();
        }
        else if (timerInterrupt == 0 && systemInterrupt == 3)
        {
            terminateProgram(0);
        }
        else if (timerInterrupt == 2 && systemInterrupt == 1)
        {
            terminateProgram(3);
        }
        else if (timerInterrupt == 2 && systemInterrupt == 2)
        {
            writeData();
            terminateProgram(3);
        }
        else if (timerInterrupt == 2 && systemInterrupt == 3)
        {
            terminateProgram(0);
        }
        else if (timerInterrupt == 0 && programInterrupt == 1)
        {
            terminateProgram(4);
        }
        else if (timerInterrupt == 0 && programInterrupt == 2)
        {
            terminateProgram(5);
        }
        else if (timerInterrupt == 0 && programInterrupt == 3)
        {
            if (pageFault == 1)
            {
                pageNumber = allocatePageFrame();
                memory[pageTableEntry][2] = (pageNumber / 10) + '0';
                memory[pageTableEntry][3] = (pageNumber % 10) + '0';
                pageTableIndex++;
                programInterrupt = 0;
            }
            else
            {
                processControlBlock.TTC--;
                terminateProgram(6);
            }
        }
        else if (timerInterrupt == 2 && programInterrupt == 1)
        {
            terminateProgram(3);
        }
        else if (timerInterrupt == 2 && programInterrupt == 2)
        {
            terminateProgram(3);
        }
        else if (timerInterrupt == 2 && programInterrupt == 3)
        {
            terminateProgram(3);
        }
        else
        {
            processControlBlock.TTC--;
            terminateProgram(3);
        }
    }

    // Read data from input file
    void readData()
    {
        string data;
        getline(inputFile, data);
        if (data[0] == '$' && data[1] == 'E' && data[2] == 'N' && data[3] == 'D')
        {
            processControlBlock.TTC--;
            terminateProgram(1);
            return;
        }
        int length = data.size();
        for (int i = 0; i < length; i++)
        {
            buffer[i] = data[i];
        }

        int buff = 0, memPtr = realAddress, end = realAddress + 10;
        while (buff < 40 && buffer[buff] != '\0' && memPtr < end)
        {
            for (int i = 0; i < 4; i++)
            {
                memory[memPtr][i] = buffer[buff];
                buff++;
            }
            memPtr++;
        }
        fill(buffer, buffer + sizeof(buffer), '\0');
        systemInterrupt = 0;
    }

    // Write data to output file
    void writeData()
    {
        processControlBlock.LLC++;
        if (processControlBlock.LLC > processControlBlock.TLL)
        {
            processControlBlock.LLC--;
            terminateProgram(2);
            return;
        }

        outputFile.open("C:/Users/devan/OneDrive/Desktop/SY-SEM-ll/OS/Project/OC_CP/output2.txt", ios::app);
        string output;

        if (realAddress != -1)
        {
            for (int i = realAddress; i < realAddress + 10; i++)
            {
                for (int j = 0; j < 4; j++)
                {
                    if (memory[i][j] == '\0')
                    {
                        memory[i][j] = ' ';
                    }

                    output += memory[i][j];
                }
            }

            outputFile << output << "\n";
        }

        systemInterrupt = 0;
        outputFile << "\n";
        outputFile.close();
    }

    // Terminate program
    void terminateProgram(int errorCode)
    {
        terminate = true;
        outputFile.open("C:/Users/devan/OneDrive/Desktop/SY-SEM-ll/OS/Project/OC_CP/output2.txt", ios::app);

        outputFile << "Job Id :" << processControlBlock.jobID << "\n";
        switch (errorCode)
        {
        case 0:
            outputFile << "successful Run\n";
            break;
        case 1:
            outputFile << "Out of Data Error\n";
            break;
        case 2:
            outputFile << " Line Limit Exceeded Error\n";
            break;
        case 3:
            outputFile << "Time Limit Exceeded Error\n";
            break;
        case 4:
            outputFile << "OpCode Error\n";
            break;
        case 5:
            processControlBlock.TTC--;
            outputFile << "Operand Error\n";
            break;
        case 6:
            outputFile << "Invalid Page Fault\n";
        }
        outputFile << "IC: " << instructionCounter << "\n";
        outputFile << "IR: ";
        for (int i = 0; i < 4; i++)
        {
            if (instructionRegister[i] != '\0')
                outputFile << instructionRegister[i];
        }
        outputFile << "\n";
        outputFile << "TTC: " << processControlBlock.TTC << "\n";
        outputFile << "LLC: " << processControlBlock.LLC << "\n";

        outputFile << "\n\n\n";
        systemInterrupt = 0;
        programInterrupt = 0;
        timerInterrupt = 0;

        outputFile.close();
    }

    // Load program from input file
    void loadProgram()
    {
        if (inputFile.is_open())
        {
            string line;
            while (getline(inputFile, line))
            {
                if (line[0] == '$' && line[1] == 'A' && line[2] == 'M' && line[3] == 'J')
                {
                    initializeSystem();
                    processControlBlock.jobID = (line[4] - '0') * 1000 + (line[5] - '0') * 100 + (line[6] - '0') * 10 + (line[7] - '0');
                    processControlBlock.TTL = (line[8] - '0') * 1000 + (line[9] - '0') * 100 + (line[10] - '0') * 10 + (line[11] - '0');
                    processControlBlock.TLL = (line[12] - '0') * 1000 + (line[13] - '0') * 100 + (line[14] - '0') * 10 + (line[15] - '0');

                    pageTablePointer = allocatePageFrame() * 10;
                    for (int i = pageTablePointer; i < pageTablePointer + 10; i++)
                    {
                        for (int j = 0; j < 4; j++)
                        {
                            memory[i][j] = '*';
                        }
                    }
                    cout << "\nPTR: " << pageTablePointer / 10 << "\n";
                    cout << "jobID: " << processControlBlock.jobID << "\nTTL: " << processControlBlock.TTL << "\nTLL: " << processControlBlock.TLL << "\n";
                }
                else if (line[0] == '$' && line[1] == 'D' && line[2] == 'T' && line[3] == 'A')
                {
                    fill(buffer, buffer + sizeof(buffer), '\0');
                    startExecution();
                }
                else if (line[0] == '$' && line[1] == 'E' && line[2] == 'N' && line[3] == 'D')
                {
                    for (int i = 0; i < 300; i++)
                    {
                        if (i == pageTablePointer)
                        {
                            //cout << "---Page Table---\n";
                        }
                        if (i == pageTablePointer + 10)
                        {
                            //cout << "--Page Table End--\n";
                        }
                        cout << " " << i << " ";

                        for (int j = 0; j < 4; j++)
                        {
                            cout << memory[i][j] << "_";
                        }
                        cout << '\n';
                    }
                }
                else
                {
                    fill(buffer, buffer + sizeof(buffer), '\0');
                    pageNumber = allocatePageFrame();
                    memory[pageTablePointer + pageTableIndex][2] = (pageNumber / 10) + '0';
                    memory[pageTablePointer + pageTableIndex][3] = (pageNumber % 10) + '0';
                    pageTableIndex++;

                    int length = line.size();

                    for (int i = 0; i < length; i++)
                    {
                        buffer[i] = line[i];
                    }

                    int buff = 0;
                    instructionCounter = pageNumber * 10;
                    int end = instructionCounter + 10;

                    while (buff < 40 && buffer[buff] != '\0' && instructionCounter < end)
                    {
                        for (int j = 0; j < 4; j++)
                        {
                            if (buffer[buff] == 'H')
                            {
                                memory[instructionCounter][j] = 'H';
                                buff++;
                                break;
                            }
                            memory[instructionCounter][j] = buffer[buff];
                            buff++;
                        }
                        instructionCounter++;
                    }
                }
            }
            inputFile.close();
        }
    }

    // Map virtual address to real address
    int mapVirtualAddress(int virtualAddress)
    {
        if (0 <= virtualAddress && virtualAddress < 100)
        {
            pageTableEntry = pageTablePointer + (virtualAddress / 10);
            if (memory[pageTableEntry][2] == '*')
            {
                programInterrupt = 3;
                handleMemoryOverflow();
            }
            else
            {
                string page;
                page = memory[pageTableEntry][2];
                page += memory[pageTableEntry][3];
                int pageNumber = stoi(page);
                realAddress = pageNumber * 10 + (virtualAddress % 10);
                return realAddress;
            }
        }
        else
        {
            programInterrupt = 2;
            handleMemoryOverflow();
        }
        return pageNumber * 10;
    }

    // Start program execution
    void startExecution()
    {
        instructionCounter = 0;
        executeProgram();
    }

    // Execute program
    void executeProgram()
    {
        while (!terminate)
        {
            bool memoryOverflow = false;
            realAddress = mapVirtualAddress(instructionCounter);
            if (programInterrupt != 0)
            {
                return;
            }

            for (int i = 0; i < 4; i++)
            {
                instructionRegister[i] = memory[realAddress][i];
            }

            instructionCounter++;

            string op;
            op += instructionRegister[2];
            op += instructionRegister[3];
            // GD - Get Data
            if (instructionRegister[0] == 'G' && instructionRegister[1] == 'D')
            {
                simulateInstruction();
                pageFault = 1;
                if (!isdigit(instructionRegister[2]) || !isdigit(instructionRegister[3]))
                {
                    programInterrupt = 2;
                    memoryOverflow = true;
                }
                else
                {
                    virtualAddress = stoi(op);
                    realAddress = mapVirtualAddress(virtualAddress);
                    systemInterrupt = 1;
                    memoryOverflow = true;
                }
            }

            // PD - Print Data
            else if (instructionRegister[0] == 'P' && instructionRegister[1] == 'D')
            {
                simulateInstruction();
                pageFault = 0;
                if (!isdigit(instructionRegister[2]) || !isdigit(instructionRegister[3]))
                {
                    programInterrupt = 2;
                    processControlBlock.TTC--;
                    memoryOverflow = true;
                }
                else
                {
                    systemInterrupt = 2;
                    virtualAddress = stoi(op);
                    realAddress = mapVirtualAddress(virtualAddress);
                    memoryOverflow = true;
                }
            }

            // H - Halt
            else if (instructionRegister[0] == 'H' && instructionRegister[1] == '\0')
            {
                simulateInstruction();
                systemInterrupt = 3;
                memoryOverflow = true;
                terminate = true;
            }

            // LR - LOAD DATA (From memory to register)
            else if (instructionRegister[0] == 'L' && instructionRegister[1] == 'R')
            {
                simulateInstruction();
                pageFault = 0;
                if (!isdigit(instructionRegister[2]) || !isdigit(instructionRegister[3]))
                {
                    programInterrupt = 2;
                    memoryOverflow = true;
                }
                else
                {
                    virtualAddress = stoi(op);
                    realAddress = mapVirtualAddress(virtualAddress);
                    for (int i = 0; i < 4; i++)
                    {
                        registerFile[i] = memory[realAddress][i];
                    }
                }
            }

            // SR - STORE (Date of register into memory)
            else if (instructionRegister[0] == 'S' && instructionRegister[1] == 'R')
            {
                simulateInstruction();
                pageFault = 1;
                if (!isdigit(instructionRegister[2]) || !isdigit(instructionRegister[3]))
                {
                    programInterrupt = 2;
                    memoryOverflow = true;
                }
                else
                {
                    virtualAddress = stoi(op);
                    realAddress = mapVirtualAddress(virtualAddress);
                    for (int i = 0; i < 4; i++)
                    {
                        memory[realAddress][i] = registerFile[i];
                    }
                }
            }

            // CR - Compare
            else if (instructionRegister[0] == 'C' && instructionRegister[1] == 'R')
            {
                simulateInstruction();
                pageFault = 0;
                if (!isdigit(instructionRegister[2]) || !isdigit(instructionRegister[3]))
                {
                    programInterrupt = 2;
                    memoryOverflow = true;
                }
                else
                {
                    virtualAddress = stoi(op);
                    realAddress = mapVirtualAddress(virtualAddress);
                    string s1, s2;
                    for (int i = 0; i < 4; i++)
                    {
                        s1 += memory[realAddress][i];
                        s2 += registerFile[i];
                    }
                    if (s1 == s2)
                    {
                        conditionCode = true;
                    }
                    else
                    {
                        conditionCode = false;
                    }
                }
            }

            // BT
            else if (instructionRegister[0] == 'B' && instructionRegister[1] == 'T')
            {
                simulateInstruction();
                pageFault = 0;
                if (!isdigit(instructionRegister[2]) || !isdigit(instructionRegister[3]))
                {
                    programInterrupt = 2;
                    memoryOverflow = true;
                }
                else
                {
                    if (conditionCode)
                    {
                        string j;
                        j += instructionRegister[2];
                        j += instructionRegister[3];
                        instructionCounter = stoi(j);
                    }
                }
            }
            else
            {
                simulateInstruction();
                programInterrupt = 1;
                systemInterrupt = 0;
                processControlBlock.TTC--;
                memoryOverflow = true;
            }

            if (memoryOverflow)
            {
                handleMemoryOverflow();
            }
        }
    }

    // Simulate instruction execution
    void simulateInstruction()
    {
        if (instructionRegister[0] == 'G' && instructionRegister[1] == 'D')
        {
            processControlBlock.TTC += 1;
        }
        else if (instructionRegister[0] == 'P' && instructionRegister[1] == 'D')
        {
            processControlBlock.TTC += 1;
        }
        else if (instructionRegister[0] == 'H')
        {
            processControlBlock.TTC += 1;
        }
        else if (instructionRegister[0] == 'L' && instructionRegister[1] == 'R')
        {
            processControlBlock.TTC += 1;
        }
        else if (instructionRegister[0] == 'S' && instructionRegister[1] == 'R')
        {
            processControlBlock.TTC += 1;
        }
        else if (instructionRegister[0] == 'C' && instructionRegister[1] == 'R')
        {
            processControlBlock.TTC += 1;
        }
        else if (instructionRegister[0] == 'B' && instructionRegister[1] == 'T')
        {
            processControlBlock.TTC += 1;
        }
        else
        {
            processControlBlock.TTC += 1;
        }

        cout << "\nTTC= " << processControlBlock.TTC;

        if (processControlBlock.TTC > processControlBlock.TTL)
        {
            timerInterrupt = 2;
            memoryOverflow = true;
        }
    }

public:
    OperatingSystem()
    {
        inputFile.open("C:/Users/devan/OneDrive/Desktop/SY-SEM-ll/OS/Project/OC_CP/input2.txt", ios::in);

        initializeSystem();
        loadProgram();
    }
};

int main()
{
    OperatingSystem os;
    return 0;
}