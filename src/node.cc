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

#include <fstream> // For reading from file
#include <bitset>  // For binary level operations like CRC
#include <algorithm>
#include "node.h"
#include "DataLinkMessage_m.h"

Define_Module(Node);

// =====================================================
// ===================== General =======================
// =====================================================

void Node::initialize()
{
    // Parameters
    window_size = 4;
    sequence_number = 7;
    // TODO: fix reading parameters error
    // window_size = getParentModule()->par("WS").intValue();
    // sequence_number = getParentModule()->par("SN").intValue();

    par_PT = 0.5;
    par_TO = 10;
    par_ED = 4;
    par_DD = 0.1;
    par_TD = 1;

    // Variables
    next_frame_num = 0;
    current_frame = 0;

    buffer.resize(sequence_number, false);
    timeout_messages.resize(sequence_number, nullptr);

    // Create the output file || clear it if exist
    output_file.open("output.txt", std::ios::trunc);
    output_file.close();
}

void Node::handleMessage(cMessage *msg)
{
    DataLinkMessage_Base *dl_msg = dynamic_cast<DataLinkMessage_Base *>(msg);

    // Sender
    // - Message from the coordinator [START]
    // - Message from myself [TIME_OUT]
    // - Message from Receiver [ACK / NACK]

    // Receiver
    // - Message from the sender [DATA]

    // Check if the message is from the coordinator
    if (dl_msg)
    {
        // - message from the other node.
        if (dl_msg->getType() == int(FrameType::DATA))
        {
            // -- DATA (Receiver <- Sender) || I am the Receiver
            if (checkCRC(dl_msg->getPayload(), dl_msg->getTrailer()))
            {
                // correct data
                if (!buffer[dl_msg->getHeader()]) // first time
                    logIt("Uploading payload=[" + deframeTheMessage(dl_msg->getPayload()) + "] and seq_num =[" + std::to_string(dl_msg->getHeader()) + "] to the network layer");
                buffer[dl_msg->getHeader()] = true; // mark it as received correct
                if (dl_msg->getHeader() == next_frame_num)
                {
                    // Update the frame that i expect then ACK
                    while (buffer[next_frame_num])
                    {
                        buffer[next_frame_num] = false;
                        next_frame_num = (next_frame_num + 1) % sequence_number;
                    }

                    logSendControl("ACK", next_frame_num, false); // TODO: handle lost here

                    DataLinkMessage_Base *ack_msg = new DataLinkMessage_Base();
                    ack_msg->setType(int(FrameType::ACK));
                    ack_msg->setHeader(next_frame_num);
                    sendDelayed(ack_msg, par_PT + par_TD, "port$o");
                }
                else
                {
                    // another frame, then NACK
                    logSendControl("NACK", next_frame_num, false); // TODO: handle lost here

                    DataLinkMessage_Base *ack_msg = new DataLinkMessage_Base();
                    ack_msg->setType(int(FrameType::NACK));
                    ack_msg->setHeader(next_frame_num);
                    sendDelayed(ack_msg, par_PT + par_TD, "port$o");
                }
            }
            // Else no reply "Slient"
        }
        else
        {
            // -- ACK / NACK (Sender <- Receiver) || I am the Sender
            if (dl_msg->getType() == int(FrameType::ACK))
            {
                // ACK (accumulate)
                int seq_num = dl_msg->getHeader(); // get control message with next seq_num
                if (seq_num >= sequence_number)    // this shouldn't happen
                    throw std::runtime_error("ERR:: Message header is wrong!");
                for (int i = current_frame; i < seq_num; i++)
                {
                    // cancel and delete all prev messages
                    if (timeout_messages[i] != nullptr) // useless condition (always exist)
                        cancelAndDelete(timeout_messages[i]);
                    timeout_messages[i] = nullptr;
                }
                current_frame = seq_num;
                EV << "Got ACK on seq_num=" << seq_num << std::endl;
            }
            else
            {
                // NACK
                int seq_num = dl_msg->getHeader(); // get control message seq_num
                if (seq_num >= sequence_number)    // this shouldn't happen
                    throw std::runtime_error("ERR:: Message header is wrong!");
                // send same frame again

                if (timeout_messages[seq_num] != nullptr) // useless condition (always exist)
                    cancelAndDelete(timeout_messages[seq_num]);
                timeout_messages[seq_num] = nullptr;

                // Send the frame again and set new timeout
                std::string line = lines[current_frame + seq_num];
                for (int i = 0; i < 4; i++)
                    line[i] = '0';
                sendMessage(line, seq_num, par_PT); // Send the correct message

                InNodeMsg_Base *alert_msg = new InNodeMsg_Base();
                alert_msg->setType(int(AlertType::TIME_OUT));
                alert_msg->setStr_data(std::to_string(seq_num).c_str());
                scheduleAt(simTime() + par_TO, alert_msg);
            }
        }
    }
    else
    {
        // - Message from coordinator or from myself
        if (msg->isSelfMessage())
        {
            // -- Message from myself
            InNodeMsg_Base *alert_msg = dynamic_cast<InNodeMsg_Base *>(msg);
            if (alert_msg->getType() == int(AlertType::TIME_OUT))
            {
                // --- Message from myself (timeout)
                int seq_num = std::stoi(alert_msg->getStr_data());
                if (seq_num >= sequence_number) // this shouldn't happen
                    throw std::runtime_error("ERR:: Failed to cast the timeout message");

                logTimeOut(seq_num);
                // Send the message again and set new timeout
                std::string line = lines[current_frame + seq_num];
                for (int i = 0; i < 4; i++)
                    line[i] = '0';
                sendMessage(line, seq_num, par_PT); // Send the correct message
                scheduleAt(simTime() + par_TO, alert_msg);
            }
            else if (alert_msg->getType() == int(AlertType::PRINT))
            {
                // --- Message from myself (print something)
                logIt(alert_msg->getStr_data());
            }
        }
        else
        {
            // -- Message from coordinator
            // --- Read the input file
            if (getIndex() == 0)
            {
                readInputFile("input0.txt");
            }
            else
            {
                readInputFile("input1.txt");
            }

            // --- Schedule (first window) frames
            for (int i = 0; i < window_size && i < lines.size(); i++)
            {

                std::string error_code = lines[i].substr(0, 4);
                // 1. Upon reading each line in the sender (before my PT)
                logLineRead(i, error_code);

                // Set Message Timout (After my PT and before Transmission)
                InNodeMsg_Base *timeout_msg = new InNodeMsg_Base();
                timeout_msg->setType(int(AlertType::TIME_OUT));
                timeout_msg->setStr_data(std::to_string(i).c_str()); // frame seq_number
                timeout_messages[i] = timeout_msg;                   // each timeout message is store in i's pos (to cencel it in future)
                // timeout = simTime + processingTime (of all prev messages - including me) + timeout timer
                scheduleAt(simTime() + ((i + 1) * par_PT) + par_TO, timeout_msg);

                // schedule message send
                sendMessage(lines[i], next_frame_num % sequence_number); // first window
                next_frame_num++;
            }
        }
    }
}

// =====================================================
// ==================== Input ==========================
// =====================================================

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

void Node::logLineRead(int frame_num, std::string error_code)
{
    omnetpp::SimTime time = simTime() + frame_num * par_PT;
    std::string data = "At time [" + time.str() + "], Node[" + std::to_string(getIndex()) + "] , Introducing channel error with code =[" + error_code + "] .";

    InNodeMsg_Base *message = new InNodeMsg_Base();
    message->setType(int(AlertType::PRINT));
    message->setStr_data(data.c_str());
    scheduleAt(time, message);
}
void Node::logSendData(omnetpp::SimTime time, DataLinkMessage_Base *msg, int modified_bit = -1, std::string loss = "No", int duplicate_ver = 0, int delay_interval = 0)
{
    std::string data = "At time [" + time.str() + "], Node[" + std::to_string(getIndex()) + "] [sent] frame with seq_num=[" + std::to_string(msg->getHeader()) + "] and payload=[" + msg->getPayload() + "] and trailer=[" + std::bitset<8>(msg->getTrailer()).to_string() + "] , Modified [" + std::to_string(modified_bit) + "] , Lost [" + (loss) + "], Duplicate [" + std::to_string(duplicate_ver) + "], Delay [" + std::to_string(delay_interval) + "].";

    InNodeMsg_Base *message = new InNodeMsg_Base();
    message->setType(int(AlertType::PRINT));
    message->setStr_data(data.c_str());
    scheduleAt(time, message);
}
void Node::logTimeOut(int seq_num)
{
    // As this is called when the timeout happend, then i will log it immediately
    logIt("Time out event at time [" + simTime().str() + "], at Node[" + std::to_string(getIndex()) + "] for frame with seq_num=[" + std::to_string(seq_num) + "]");
}
void Node::logSendControl(std::string control, int seq_num, bool loss)
{
    omnetpp::SimTime time = simTime() + par_PT;
    std::string data = "At time[" + time.str() + "], Node[" + std::to_string(getIndex()) + "] Sending [" + control + "] with number [" + std::to_string(seq_num) + "] , loss [" + (loss ? "Yes" : "No") + " ]";

    InNodeMsg_Base *message = new InNodeMsg_Base();
    message->setType(int(AlertType::PRINT));
    message->setStr_data(data.c_str());
    scheduleAt(time, message);
}
void Node::logReceiveData()
{
    // I think this will be log immediatly
}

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
void Node::sendMessage(std::string line, int seq_num, double time_delay)
{
    // Get message data & errors
    std::string error_code = line.substr(0, 4);
    std::string msg_data = line.substr(5);
    std::string framed_message = frameTheMessage(msg_data);
    // create a new DataLinkMessage
    DataLinkMessage_Base *dl_message = new DataLinkMessage_Base();
    dl_message->setHeader(seq_num);
    dl_message->setTrailer(calcCRC(framed_message)); // crc
    dl_message->setType(int(FrameType::DATA));

    // Errors_flags
    bool modification = false, loss = false, duplication = false, delay = false;
    if (error_code[0] == '1')
        modification = true;
    if (error_code[1] == '1')
        loss = true;
    if (error_code[2] == '1')
        duplication = true;
    if (error_code[3] == '1')
        delay = true;
    // Erorrs Params
    int modified_bit = -1;
    int duplicate_ver = 0;
    double delay_interval = 0;
    std::string loss_str = "No";

    if (modification)
    {
        // Each char is byte, each byte is 8 bits
        modified_bit = int(uniform(0, framed_message.size() * 8));
        // toggle 1 bit in the framed_message
        char selected_char = framed_message[modified_bit / 8];
        std::bitset<8> bits(selected_char);
        bits[modified_bit % 8] = !bits[modified_bit % 8];
        selected_char = static_cast<char>(bits.to_ulong());
        framed_message[modified_bit / 8] = selected_char;
    }
    if (loss)
        loss_str = "Yes";
    if (delay)
        delay_interval = par_ED;

    omnetpp::SimTime time = (next_frame_num + 1) * par_PT; // this is the time delay before i send msg (that will be logged before transimission)
    if (time_delay >= 0)
        time = time_delay;

    dl_message->setPayload(framed_message.c_str());
    // Send the message
    // - Case no error
    if (error_code == "0000") // No Error
    {
        // log Data transmission
        logSendData(simTime() + time, dl_message, modified_bit, loss_str, duplicate_ver, delay_interval);
        // Send the message (transmission = TD)
        sendDelayed(dl_message, time + par_TD, "port$o");
    }
    else if (error_code.substr(1) == "001") // Delay (x001)
    {
        // log Data transmission
        logSendData(simTime() + time, dl_message, modified_bit, loss_str, duplicate_ver, delay_interval);
        // Send the message (transmission = TD + ED)
        sendDelayed(dl_message, time + par_TD + par_ED, "port$o");
    }
    else if (error_code.substr(1) == "010") // Duplication (x010)
    {
        DataLinkMessage_Base *dl_message2 = dl_message->dup(); // duplicate the message

        // log Data transmission
        duplicate_ver++;
        logSendData(simTime() + time, dl_message, modified_bit, loss_str, duplicate_ver, delay_interval);
        // Send the message (transmission = TD)
        sendDelayed(dl_message, time + par_TD, "port$o");

        // log Data transmission
        duplicate_ver++;
        time += par_DD;
        logSendData(simTime() + time, dl_message2, modified_bit, loss_str, duplicate_ver, delay_interval);
        // Send the message (transmission = TD)
        sendDelayed(dl_message2, time + par_TD, "port$o");
    }
    else if (error_code.substr(1) == "011") // Delay and Duplication (x011)
    {
        DataLinkMessage_Base *dl_message2 = dl_message->dup(); // duplicate the message

        // log Data transmission
        duplicate_ver++;
        logSendData(simTime() + time, dl_message, modified_bit, loss_str, duplicate_ver, delay_interval);
        // Send the message (transmission = TD + ED)
        sendDelayed(dl_message, time + par_TD + par_ED, "port$o");

        // log Data transmission
        duplicate_ver++;
        time += par_DD;
        logSendData(simTime() + time, dl_message2, modified_bit, loss_str, duplicate_ver, delay_interval);
        // Send the message (transmission = TD + ED)
        sendDelayed(dl_message2, time + par_TD + par_ED, "port$o");
    }
    else if (error_code[1] == '1' && error_code[2] == '0') // loss but not duplication (x10x) [modificatoin is already handeled]
    {
        // log Data transmission
        logSendData(simTime() + time, dl_message, modified_bit, loss_str, duplicate_ver, delay_interval);
        // Send the message (transmission = TD)
        // sendDelayed(dl_message, time + par_TD, "port$o");// sorry bro :(
    }
    else if (error_code[1] == '1' && error_code[2] == '1') // loss and duplication (x11x) [modificatoin is already handeled]
    {
        DataLinkMessage_Base *dl_message2 = dl_message->dup(); // duplicate the message

        // log Data transmission
        duplicate_ver++;
        logSendData(simTime() + time, dl_message, modified_bit, loss_str, duplicate_ver, delay_interval);
        // Send the message (transmission = TD + ED)
        // sendDelayed(dl_message, time + par_TD + par_ED, "port$o"); // sorry bro :(

        // log Data transmission
        duplicate_ver++;
        time += par_DD;
        logSendData(simTime() + time, dl_message2, modified_bit, loss_str, duplicate_ver, delay_interval);
        // Send the message (transmission = TD + ED)
        // sendDelayed(dl_message2, time + par_TD + par_ED, "port$o"); // sorry bro :(
    }
}
