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

#ifndef __NETWORK_PROJECT_NODE_H_
#define __NETWORK_PROJECT_NODE_H_

#include <omnetpp.h>
#include <vector>
#include "DataLinkMessage_m.h"
using namespace omnetpp;

enum class FrameType
{
    NACK, // 0
    ACK,  // 1
    DATA  // 2
};

/**
 * TODO - Generated class
 */
class Node : public cSimpleModule
{
private:
    std::vector<std::string> lines;
    int window_size;
    std::vector<cMessage *> timeout_msgs;

    // ========== Methods
    void readInputFile(std::string file_path);
    // ================== Framing (Tested ")
    std::string frameThePayload(std::string payload);
    std::string deframeThePayload(std::string framed_payload);
    // ================== CRC (Tested ")
    char calcCRC(std::string framed_payload);
    bool checkCRC(std::string framed_payload, uint8_t trailer);
    // ================== Output
    bool Node::logIt(std::string line);
    // ================== Communication
    // void sendFrame(FrameType frame_type, std::string payload);
    // void sendNACK(std::string payload);
    // void sendACK(std::string payload);
    // void sendDATA(std::string payload);
    // void scheduleTimeout(FrameType frame_type, std::string payload);

protected:
    virtual void initialize();
    virtual void handleMessage(cMessage *msg);
};

#endif
