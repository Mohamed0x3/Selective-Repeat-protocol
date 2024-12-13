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

package network_project;

//
// TODO auto-generated module
//
simple Node
{
parameters:
    // Node config
    int WS;    // window Size
    int SN;    // Sequence Number
    double TO; // TimeOut interval
    // Parameters
    double PT; // Processing Time
    double TD; // Transmission Delay
    double ED; // Error Delay
    double DD; // Duplication Delay
    double LP; // fram Loss Probability
gates:
    input coordinator;
    // In-Out
    inout port; // for pair-node communication
}
