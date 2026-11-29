#include "logger.h"
#include "util.h"

// File persistence for savegame.txt and game_summary.txt using primitive variables

#include <fstream>
#include <sstream>
#include <string>

using namespace std;

namespace
{
    bool readLabeledValue(ifstream& file,const string& label,string& value)
    {
        string line;
        if (!getline(file,line)) return false;
        const string prefix=label+"=";
        if (line.compare(0,prefix.size(),prefix)!=0) return false;
        value=line.substr(prefix.size());
        return true;
    }

    bool readLabeledInt(ifstream& file,const string& label,int& value)
    {
        string text;
        if (!readLabeledValue(file,label,text)) return false;
        try
        {
            size_t used=0;
            value=stoi(text,&used);
            return used==text.size();
        }
        catch (...)
        {
            return false;
        }
    }

    bool readSymbols(ifstream& file,const string& label,char* symbols,int count)
    {
        string text;
        if (!readLabeledValue(file,label,text)) return false;
        stringstream values(text);
        string token;
        for (int i=0;i<count;i++)
        {
            if (!getline(values,token,',')) return false;
            if (token=="-") symbols[i]=ENT_NONE;
            else if (token.size()==1) symbols[i]=token[0];
            else return false;
        }
        return !getline(values,token,',');
    }

    void writeSymbols(ofstream& file,const char* symbols,int count)
    {
        for (int i=0;i<count;i++)
        {
            if (i>0) file<<',';
            if (symbols[i]==ENT_NONE) file<<'-';
            else file<<symbols[i];
        }
        file<<'\n';
    }

    bool loadLegacySave(ifstream& file,
                        int& playerFloor,int& playerRoom,int& energy,int& time,int& score,
                        char inventory[MAX_INVENTORY_CAPACITY],int& inventoryCount,
                        bool objectives[NUM_OBJECTIVES],int& emergencyTripsLeft,
                        char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
                        int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
    {
        file.clear();
        file.seekg(0);
        if (!(file>>playerFloor>>playerRoom>>energy>>time>>score>>inventoryCount>>emergencyTripsLeft)) 
            return false;

        if (playerFloor<1 || playerFloor>NUM_FLOORS || playerRoom<1 || playerRoom>ROOMS_PER_FLOOR|| energy<0||energy>MAX_ENERGY||
            time<0||time>MAX_TIME||score<0|| inventoryCount<0||inventoryCount>MAX_INVENTORY_CAPACITY||emergencyTripsLeft<0)
            return false;

        for (int i=0;i<MAX_INVENTORY_CAPACITY;i++)
        {
            int value;
            if (!(file>>value)||value<0||value>255) return false;
            inventory[i]=static_cast<char>(value);
        }
        for (int i=0;i<NUM_OBJECTIVES;i++)
        {
            int value;
            if (!(file>>value)||(value!=0&&value!=1)) return false;
            objectives[i]=(value==1);
        }
        for (int f=0;f<NUM_FLOORS;f++)
        {
            for (int r=0;r<ROOMS_PER_FLOOR;r++)
            {
                if (!(file>>entityCounts[f][r])||entityCounts[f][r]<0||entityCounts[f][r]>MAX_ENTITIES_PER_ROOM) return false;
                for (int e=0;e<MAX_ENTITIES_PER_ROOM;e++)
                {
                    int value;
                    if (!(file>>value)||value<0||value>255) return false;
                    roomEntities[f][r][e]=static_cast<char>(value);
                }
            }
        }
        return true;
    }
}
void writeGameSummaryReport(
    const char* filename,
    int score,
    int remainingEnergy,
    int remainingTime,
    const bool objectives[NUM_OBJECTIVES],
    bool victory)
{
    if (filename==nullptr || objectives==nullptr)
    {
        return;
    }
    ofstream file1(filename);
    if (!file1)
    {
        return;
    }

    file1<<"THE LAST TRAIN - GAME SUMMARY\n";
    file1<<"==============================\n";
    file1<<"Result: "<<(victory ? "Victory" : "Game ended")<<"\n";
    file1<<"Score: "<<score<<"\n";
    file1<<"Energy remaining: "<<remainingEnergy<<"\n";
    file1<<"Time remaining: "<<remainingTime<<"\n\n";
    file1<<"Objectives:\n";
    for (int i=0; i<NUM_OBJECTIVES; i++)
    {
        if (i==OBJ_MISSION_FAILED&&victory)
        {
            continue;
        }
        file1<<"Objective "<<i+1<<": "
            <<(objectives[i] ? "Complete" : "Incomplete")
            <<"\n";
    }
    file1.close();
}


bool saveGameStateToFile(
    const char* filename,
    int playerFloor,int playerRoom,
    int energy,int time,int score,
    const char inventory[MAX_INVENTORY_CAPACITY],
    int inventoryCount,
    const bool objectives[NUM_OBJECTIVES],
    int emergencyTripsLeft,
    const char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    const int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    if (filename==nullptr || inventory==nullptr || objectives==nullptr || roomEntities==nullptr || entityCounts==nullptr || inventoryCount<0 || inventoryCount>MAX_INVENTORY_CAPACITY)
    {
        return false;
    }
    ofstream saveFile(filename);
    if (!saveFile)
    {
        return false;
    }
    saveFile<<"PLAYER_FLOOR="<<playerFloor<<'\n';
    saveFile<<"PLAYER_ROOM="<<playerRoom<<'\n';
    saveFile<<"ENERGY="<<energy<<'\n';
    saveFile<<"TIME="<<time<<'\n';
    saveFile<<"SCORE="<<score<<'\n';
    saveFile<<"INVENTORY_COUNT="<<inventoryCount<<'\n';
    saveFile<<"EMERGENCY_TRIPS_LEFT="<<emergencyTripsLeft<<'\n';
    saveFile<<"INVENTORY_SYMBOLS=";
    writeSymbols(saveFile,inventory,MAX_INVENTORY_CAPACITY);
    const char* objectiveNames[NUM_OBJECTIVES]={
        "MASTER_KEY","CLUE_4","CLUE_2","CLUE_7","CABINET_UNLOCKED","TRAIN_KEY",
        "FUSE_COLLECTED","FUSE_INSTALLED","LIFT_PASS","LIFT2_ACTIVE",
        "PASSENGER_RESCUED","CAT_CARRIER","CAT_SECURED","TRAIN_PREPARED",
        "MISSION_WON","MISSION_FAILED"};
    saveFile<<"OBJECTIVES:\n";
    for (int i=0;i<NUM_OBJECTIVES;i++)
        saveFile<<objectiveNames[i]<<'='<<(objectives[i]?"YES":"NO")<<'\n';
    saveFile<<"ROOM_ENTITIES:\n";
    for (int floor=0; floor<NUM_FLOORS; floor++)
    {
        for (int room=0; room<ROOMS_PER_FLOOR; room++)
        {
            if (entityCounts[floor][room]<0 || entityCounts[floor][room]>MAX_ENTITIES_PER_ROOM)
            {
                return false;
            }
            string roomName="F"+to_string(floor+1)+"_R"+to_string(room+1);
            saveFile<<roomName<<"_COUNT="<<entityCounts[floor][room]<<'\n';
            saveFile<<roomName<<"_ITEMS=";
            writeSymbols(saveFile,roomEntities[floor][room],MAX_ENTITIES_PER_ROOM);
        }
    }
    return static_cast<bool>(saveFile);
}


bool loadGameStateFromFile(
    const char* filename,
    int& playerFloor,int& playerRoom,
    int& energy,int& time,int& score,
    char inventory[MAX_INVENTORY_CAPACITY],
    int& inventoryCount,
    bool objectives[NUM_OBJECTIVES],
    int& emergencyTripsLeft,
    char roomEntities[NUM_FLOORS][ROOMS_PER_FLOOR][MAX_ENTITIES_PER_ROOM],
    int entityCounts[NUM_FLOORS][ROOMS_PER_FLOOR])
{
    if (filename==nullptr || inventory==nullptr || objectives==nullptr || roomEntities==nullptr || entityCounts==nullptr)
    {
        return false;
    }
    ifstream loadFile(filename);
    if (!loadFile)
    {
        return false;
    }
    string firstLine;
    if (!getline(loadFile,firstLine))
        return false;
    if (firstLine.rfind("PLAYER_FLOOR=",0)!=0)
        return loadLegacySave(loadFile,playerFloor,playerRoom,energy,time,score,  //line 67 logger.cpp
                              inventory,inventoryCount,objectives,emergencyTripsLeft,
                              roomEntities,entityCounts);
    try 
    { playerFloor=stoi(firstLine.substr(13)); 
    }
    catch (...) 
    { return false; 
    }
    if (!readLabeledInt(loadFile,"PLAYER_ROOM",playerRoom)||
        !readLabeledInt(loadFile,"ENERGY",energy)||
        !readLabeledInt(loadFile,"TIME",time)||
        !readLabeledInt(loadFile,"SCORE",score)||
        !readLabeledInt(loadFile,"INVENTORY_COUNT",inventoryCount)||
        !readLabeledInt(loadFile,"EMERGENCY_TRIPS_LEFT",emergencyTripsLeft)) return false;
    if (playerFloor<1 || playerFloor>NUM_FLOORS ||
        playerRoom<1 || playerRoom>ROOMS_PER_FLOOR ||
        energy<0 || energy>MAX_ENERGY || time<0 || time>MAX_TIME ||
        score<0 || inventoryCount<0 || inventoryCount>MAX_INVENTORY_CAPACITY || emergencyTripsLeft<0)
    {
        return false;
    }
    if (!readSymbols(loadFile,"INVENTORY_SYMBOLS",inventory,MAX_INVENTORY_CAPACITY)) return false;
    const char* objectiveNames[NUM_OBJECTIVES]={
        "MASTER_KEY","CLUE_4","CLUE_2","CLUE_7","CABINET_UNLOCKED","TRAIN_KEY",
        "FUSE_COLLECTED","FUSE_INSTALLED","LIFT_PASS","LIFT2_ACTIVE",
        "PASSENGER_RESCUED","CAT_CARRIER","CAT_SECURED","TRAIN_PREPARED",
        "MISSION_WON","MISSION_FAILED"};
    string line;
    if (!getline(loadFile,line)||line!="OBJECTIVES:") return false;
    for (int i=0; i<NUM_OBJECTIVES; i++)
    {
        string value;
        if (!readLabeledValue(loadFile,objectiveNames[i],value)||(value!="YES"&&value!="NO")) return false;
        objectives[i]=(value=="YES");
    }
    if (!getline(loadFile,line)||line!="ROOM_ENTITIES:") return false;
    for (int floor=0; floor<NUM_FLOORS; floor++)
    {
        for (int room=0; room<ROOMS_PER_FLOOR; room++)
        {
            string roomName="F"+to_string(floor+1)+"_R"+to_string(room+1);
            if (!readLabeledInt(loadFile,roomName+"_COUNT",entityCounts[floor][room])||
                entityCounts[floor][room]<0||entityCounts[floor][room]>MAX_ENTITIES_PER_ROOM||
                !readSymbols(loadFile,roomName+"_ITEMS",roomEntities[floor][room],MAX_ENTITIES_PER_ROOM)) return false;
        }
    }
    return true;
}
