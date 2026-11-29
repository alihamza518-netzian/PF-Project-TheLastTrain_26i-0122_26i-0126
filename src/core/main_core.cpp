#include "simulator.h"
#include "level.h"
#include "logger.h"
#include "viewer_iface.h"
#include <iostream>
#include<limits>

int main() {
    // Player State Primitives
    int playerFloor = 1;
    int playerRoom = 1;
    bool playerSelectsStart = false;
    int energy = INITIAL_ENERGY;
    int time = INITIAL_TIME;
    int score = INITIAL_SCORE;
    
    char inventory[MAX_INVENTORY_CAPACITY];
    int inventoryCount = 0;
    int emergencyTripsLeft = 0;

    // Objective State Booleans
    bool objectives[NUM_OBJECTIVES] = { false };

    // Building Connectivity & Entity Parallel Matrices
    char horizontalConn[NUM_FLOORS][ROOMS_PER_FLOOR - 1];
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM];
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR] = { 0 };

    const char* mapFile = "data/building.txt";
    const char* initStateFile = "data/initial-state.txt";

    if (!loadBuildingMap(mapFile, horizontalConn, roomEntities, entityCounts)) {
        std::cerr << "Error: Could not load " << mapFile << "\n";
        return 1;
    }

    if (!loadInitialState(initStateFile, playerFloor, playerRoom, playerSelectsStart,
                          energy, time, score,
                          inventory, inventoryCount, objectives, emergencyTripsLeft)) {
        std::cerr << "Error: Could not load " << initStateFile << "\n";
        return 1;
    }

    if (playerSelectsStart)
    {
        while (true)
        {
            int selectedFloor;
            int selectedRoom;
            std::cout << "Choose your starting floor and room (example: 1 1): ";

            if (!(std::cin >> selectedFloor >> selectedRoom))
            {
                if (std::cin.eof())
                {
                    std::cerr << "No starting location was entered.\n";
                    return 1;
                }

                

                std::cin.clear();
                std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                std::cout << "Enter two numbers for a reachable room.\n";
                continue;
            }

            bool hasMasterKey=false;
            for (int i=0;i<inventoryCount;i++)
            {
                if (inventory[i]==ENT_MASTER_KEY)
                {
                    hasMasterKey=true;
                    break;
                }
            }

            if (selectedFloor==3&&selectedRoom>=2&&selectedRoom<=4&&!hasMasterKey)
            {
                std::cout<<"You would be trapped in F3-R"<<selectedRoom
                        <<" without the Master Key. Choose another starting room.\n";
                continue;
            }

            if (!validateStartingRoom(selectedFloor, selectedRoom, horizontalConn))
            {
                std::cout<<"That room is outside the building or cannot be reached from F1-R1.\n";
                continue;
            }

            playerFloor = selectedFloor;
            playerRoom = selectedRoom;
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            break;
        }
    }

    runSimulation(playerFloor, playerRoom, energy, time, score,
                  inventory, inventoryCount, objectives, emergencyTripsLeft,
                  horizontalConn, roomEntities, entityCounts);
    
    std::cout << "\nPress Enter to close...";        
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n'); 
    std::cin.get();

    

    return 0;
}
