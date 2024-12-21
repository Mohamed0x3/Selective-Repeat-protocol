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
    PRINT,    // 0
    TIME_OUT, // 1
    READ_NEXT // 2 - Read and send the next message
};

/**
 * TODO - Generated class
 */
class Node : public cSimpleModule
{
private:
    std::vector<InNodeMsg_Base *> timeout_messages; // [sequence_number] TimeOut messages (in case ACK - cancel it | else send it again)
    std::vector<std::string> buffer_data;           // [sequence number] buffer
    std::vector<bool> buffer;                       // [sequence number] buffer
    std::ofstream output_file;                      // output file

    int base_seq_num; // [0, sequence_number[
                      // Sender: buffer start index (expected ACK)
                      // Receiver: buffer start index (expected frame)
    int curr_seq_num; // [0, sequence_number[ => (curr_seq_num - base_seq_num) < window_size
                      // Sender: next frame to send

    // Simulation
    std::vector<std::string> lines; // vector of all lines
    int line_index;                 // index of the line

    // Statistics @finish
    int sender_node_index; // will need this in stats print @finish
    int num_of_acc_frames;
    omnetpp::SimTime last_acc_frame_time;

    bool no_nack; // Allow sending Nack 1 time

    // ========== Methods
    void readInputFile(std::string file_path);
    bool isWindowFull();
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
    void logReceiveData(std::string data, int seq_num);
    // ================== Communication
    void readAndSendNextMessage();
    void sendMessage(std::string line, int seq_num, bool again = false);

    // ================== Handling Message
    void handleSelfMessage(cMessage *msg);
    void handleSenderMessage(DataLinkMessage_Base *dl_msg);
    void handleReceiverMessage(DataLinkMessage_Base *dl_msg);



    // ================== Finish
    void finish() override;

protected:
    virtual void initialize() override;
    virtual void handleMessage(cMessage *msg) override;
};

#endif
