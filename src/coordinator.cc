//
// This program is free software: you can redistribute it and/or modify
// it under the terms of the GNU Lesser General Public License as published by
// the Free Software Foundation, either version 3 of the License, or
// (at your option) any later version.
// 
// This program is distributed in the hope that it will be useful,
// but WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
// GNU Lesser General Public License for more details.
// 
// You should have received a copy of the GNU Lesser General Public License
// along with this program.  If not, see http://www.gnu.org/licenses/.
// 

#include "coordinator.h"
#include <fstream> // For file reading


Define_Module(Coordinator);

void Coordinator::initialize()
{
    std::ifstream file("coordinator.txt");
    std::string line;

    if (!file.is_open())
    {
        // Couldn't open the file!
        throw std::runtime_error("ERR:: Failed to open file: coordinator.txt");
    }

    if (std::getline(file, line))
    {
        // assign sender node index
        node_id = atoi(line.substr(0, 1).c_str()); // [int] read first integer [0, 1]

        // schedule message at the start time to start
        double start_time = atof(line.substr(2, line.size()).c_str()); // [double] read time [0, ..[
        scheduleAt(simTime() + start_time, new cMessage(""));
    }
    else
    {
        // couldn't read the line from the file!
        throw std::runtime_error("ERR:: Failed to read line @file: coordinator.txt");
    }
}

void Coordinator::handleMessage(cMessage *msg)
{
    if (msg->isSelfMessage())
    {
        msg->setName("START");
        send(msg, "node", node_id); // Send the message to the initial node
    }
    else
    {
        throw std::runtime_error("ERR:: coordinator received something from another node!!"); // will not happen
    }
}
