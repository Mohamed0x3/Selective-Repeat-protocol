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
#include <fstream>
#include "DataLinkMessage_m.h"
#include "InNodeMsg_m.h"
using namespace omnetpp;

enum class FrameType
{
    NACK, // 0
    ACK,  // 1
    DATA  // 2
};

enum class AlertType
{
    PRINT,         // 0
    TIME_OUT,      // 1
    PRINT_AND_NEXT // - TODO: Print and send the next message
};

/**
 * TODO - Generated class
 */
class Node : public cSimpleModule
{
private:
    std::vector<std::string> lines;                 // vector of all lines
    int window_size;                                // window size
    int sequence_number;                            // sequence number
    std::vector<InNodeMsg_Base *> timeout_messages; // [window_size] TimeOut messages (in case ACK - cancel it | else send it again)
    std::vector<bool> buffer;                       // [sequence number] buffer
    std::ofstream output_file;                      // output file
    int next_frame_num;                             // in case of sender: this is the next frame num to send
                                                    // in case of receiver: this is the next seq_num to expect
    int current_frame;                              // Sender buffer start index

    double par_TO; // timeout
    // in the sender
    double par_PT; // processing
    double par_DD; // duplication error
    // In the connection
    double par_ED; // delay error
    double par_TD; // transmission delay
    // ========== Methods
    void readInputFile(std::string file_path);
    // ================== Framing (Tested ")
    std::string frameTheMessage(std::string payload);
    std::string deframeTheMessage(std::string framed_payload);
    // ================== CRC (Tested ")
    char calcCRC(std::string framed_payload);
    bool checkCRC(std::string framed_payload, uint8_t trailer);
    // ================== Output
    void logIt(std::string line);
    void logLineRead(int frame_num, std::string error_code);
    void logSendData(omnetpp::SimTime time, DataLinkMessage_Base *msg, int modified_bit, std::string loss, int duplicate_ver, int delay_interval);
    void logTimeOut(int index_in_window);
    void logSendControl(std::string contorl, int seq_num, bool loss);
    void logReceiveData();
    // ================== Communication
    void sendMessage(std::string line, int frame_num, double time_delay = -1);
    // void sendFrame(FrameType frame_type, std::string payload);
    // void sendNACK(std::string payload);
    // void sendACK(std::string payload);
    // void scheduleTimeout(FrameType frame_type, std::string payload);

protected:
    virtual void initialize();
    virtual void handleMessage(cMessage *msg);
};

#endif
