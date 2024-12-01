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

#include "node.h"
#include <fstream>             // For reading from file
#include <bitset>              // For binary level operations like CRC
#include "DataLinkMessage_m.h" // For DL_Message

Define_Module(Node);

// =====================================================
// ===================== General =======================
// =====================================================

void Node::initialize()
{
    // Parameters
    window_size = 4;
    sequence_number = 7;
    // TODO: fix this error
    // window_size = getParentModule()->par("WS").intValue();
    // sequence_number = getParentModule()->par("SN").intValue();

    // Variabales
    int next_frame_num = 0; // Receiver expect this as next frame
                            // Sender will send this as next frame

    buffer.resize(sequence_number, false);
    timeout_messages.resize(window_size, nullptr);

    // Create the output file
    output_file.open("ouptut.txt");
    output_file.close();
}

void Node::handleMessage(cMessage *msg)
{
    // // TODO - Generated method body
    // // Check if the message is from the coordinator
    // DataLinkMessage_Base *dl_msg = dynamic_cast<DataLinkMessage_Base *>(msg);

    // if (dl_msg)
    // {
    //     // - message from the other node.
    //     return;
    // }
    // else
    // {
    //     // - Message from coordinator or from myself
    //     if (msg->isSelfMessage())
    //     {
    //         // -- Message from myself (timeout)
    //         int index = 0;
    //         while (timeout_messages[index] != msg)
    //             index++;
    //         // Send the message again and send new timeout
    //         scheduleAt(simTime() + (getParentModule()->par("PT").doubleValue() * (next_frame_num + 1)) + getParentModule()->par("TO").doubleValue(), timeout_msg);
    //         return;
    //     }
    //     else
    //     {
    //         // -- Message from coordinator
    //         // --- Read the input file
    //         if (getIndex() == 0)
    //         {
    //             EV << "node 1 was here" << std::endl;
    //             readInputFile("input0.txt");
    //         }
    //         else
    //         {
    //             EV << "node 1 was here" << std::endl;
    //             readInputFile("input1.txt");
    //         }
    //         // --- Schedule first WS frames
    //         for (int i = 0; i < window_size && i < lines.size(); i++)
    //         {

    //             std::string error_code = lines[i].substr(0, 4);
    //             // 1. Upon reading each line in the sender
    //             logIt("At time [" + simTime().str() + "], Node[" + std::to_string(getIndex()) + "] , Introducing channel error with code =[" + error_code + "] .");

    //             // Set Message Timout
    //             cMessage *timeout_msg = new cMessage("TIME_OUT");
    //             timeout_messages.push_back(timeout_msg); // each timeout message is store in i's pos (to cencel it in future)
    //             // timeout = simTime + processingTime (of all prev messages) + timeout timer
    //             scheduleAt(simTime() + (getParentModule()->par("PT").doubleValue() * (i + 1)) + getParentModule()->par("TO").doubleValue(), timeout_msg);
    //             // Set ack buffer
    //             buffer.push_back(false); // when receive ack will update it

    //             // schedule message send
    //             sendMessage(lines[i], frame_num); // first window

    //             send_frame_num++;
    //         }
    //     }
    // }
}

void Node::readInputFile(std::string file_path)
{
    std::ifstream fstream;
    std::string line;
    fstream.open(file_path, std::ifstream::in);
    if (fstream.is_open())
    {
        // read all the lines
        while (getline(fstream, line))
        {
            lines.push_back(line);
            //            EV << "read line: "<< line<<std::endl;
        }
        // close the file after reading all the lines
        fstream.close();
    }
    else
    {
        // Couldn't open the file!
        throw std::runtime_error("ERR:: Failed to open file: input[i].txt");
    }
    //    EV << "Finished :)" << endl; // Testing
}

// =====================================================
// ================ Framing/De-Framing =================
// =====================================================

std::string Node::frameTheMessage(std::string payload)
{
    char flag = '$';
    char escape = '/';

    std::string framed_payload = "";
    framed_payload = flag;
    for (const char &ch : payload)
    {
        if (ch == flag || ch == escape)
        {
            framed_payload += escape;
            framed_payload += ch;
        }
        else
        {
            framed_payload += ch;
        }
    }
    framed_payload += flag;

    return framed_payload;
}

std::string Node::deframeTheMessage(std::string framed_payload)
{
    char flag = '$';
    char escape = '/';

    std::string payload = "";
    int size = framed_payload.size();
    // skip first and last char (flags)
    for (int i = 1; i < size - 1; i++)
    {
        if (framed_payload[i] == escape)
            i++;                       // escape the escape ")
        if (framed_payload[i] == flag) // do we need this check!! don't we know the payload size?!
            break;
        payload += framed_payload[i];
    }

    return payload;
}

// =====================================================
// ======================= CRC =========================
// =====================================================

char Node::calcCRC(std::string framed_payload)
{
    const uint8_t g = 0x1D; // CRC-8 polynomial (commonly used)
    uint8_t crc = 0x00;     // Initial CRC value

    for (const char &ch : framed_payload)
    {
        crc ^= static_cast<uint8_t>(ch); // XOR the current byte with the CRC

        // Process each bit of the current byte
        for (int i = 0; i < 8; i++)
            // Check if MSB is 1
            if (crc & 0x80)
                crc = (crc << 1) ^ g; // Shift left by 1 then XOR with generator
            else
                crc <<= 1; // Just shift left by 1
    }

    return crc; // Return CRC as a uint8_t
}

bool Node::checkCRC(std::string framed_payload, uint8_t trailer)
{
    uint8_t crc = calcCRC(framed_payload);

    if (crc == trailer)
        return true;
    return false;
}

// =====================================================
// ======================= Output ======================
// =====================================================

void Node::logIt(std::string line)
{
    // log to console
    EV << line << endl;
    // log to file
    output_file.open("output.txt", std::fstream::app);
    if (!output_file.is_open())
        throw std::runtime_error("ERR:: Failed to open file: input[i].txt");
    output_file << line << endl;
    output_file.close();
}

// =====================================================
// =================== Communication ===================
// =====================================================
void Node::sendMessage(std::string line, int frame_num)
{
    // Get message data & errors
    std::string error_code = lines[frame_num].substr(0, 4);
    std::string msg_data = lines[frame_num].substr(5);
    // create a new DataLinkMessage
    DataLinkMessage_Base *dl_message = new DataLinkMessage_Base();
    dl_message->setHeader(frame_num);
    dl_message->setTrailer(calcCRC(frameTheMessage(msg_data))); // crc
    dl_message->setType(int(FrameType::DATA));

    // Errors
    bool modification = false, loss = false, duplication = false, delay = false;
    if (error_code[0] == '1')
        modification = true;
    if (error_code[1] == '1')
        loss = true;
    if (error_code[2] == '1')
        duplication = true;
    if (error_code[3] == '1')
        delay = true;

    // 2. Before transmission of any data frame (even if the message will be lost later)
    logIt("At time [18], Node[" + std::to_string(getIndex()) + "] [sent] frame with seq_num=[" + std::to_string(frame_num) + "] and payload=[$8_I hope$] and trailer=[00010001] , Modified [13] , Lost [" + (loss ? "Yes" : "No") + "], Duplicate [0], Delay [0].");

    // Send the message
    // - Case no error
    if (!modification && !loss && !duplication && !delay)
    {
        dl_message->setPayload(frameTheMessage(msg_data).c_str());
        // TODO: Send the message
    }
}
