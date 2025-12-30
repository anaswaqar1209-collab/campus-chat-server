#include "common.h"

struct StationNode {
    int connFD;
    string stationID;
    bool inUse;
    int clientUdpPort; 
};

StationNode stations[MAX_STATIONS];
mutex stationLock;
bool serverRunning = true;

void udpHeartbeatListener() {
    int udpSock = socket(AF_INET, SOCK_DGRAM, 0);
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT_UDP_SERVER);
    serverAddr.sin_addr.s_addr = INADDR_ANY;

    bind(udpSock, (struct sockaddr*)&serverAddr, sizeof(serverAddr));
    char buffer[BUFF_MAX];
    while (serverRunning) {
        recvfrom(udpSock, buffer, BUFF_MAX, 0, NULL, NULL);
    }
    close(udpSock);
}

void handleStation(int clientSocket, int slotID) {
    char buffer[BUFF_MAX];
    string myName, myKey;
    int myUdpPort;

    // Login Data Receive
    memset(buffer, 0, BUFF_MAX);
    if(recv(clientSocket, buffer, BUFF_MAX, 0) <= 0) return;
    myName = buffer;

    memset(buffer, 0, BUFF_MAX);
    recv(clientSocket, buffer, BUFF_MAX, 0);
    myKey = buffer;

    memset(buffer, 0, BUFF_MAX);
    recv(clientSocket, buffer, BUFF_MAX, 0);
    myUdpPort = stoi(buffer);

    // Auth Check
    if (isValidCampus(myName) && myKey == "NU-123") {
        stationLock.lock();
        stations[slotID].stationID = myName;
        stations[slotID].inUse = true;
        stations[slotID].clientUdpPort = myUdpPort; 
        stationLock.unlock();
        
        send(clientSocket, "OK", 2, 0);
        cout << GREEN << "[+] " << myName << " Connected." << RESET << endl;
    } 
    else {
        send(clientSocket, "FAIL", 4, 0);
        close(clientSocket); 
        stations[slotID].inUse = false; 
        return;
    }

    // Chat Loop
    while (true) {
        string targetName, msgContent;

        memset(buffer, 0, BUFF_MAX);
        if (recv(clientSocket, buffer, BUFF_MAX, 0) <= 0) break;
        targetName = buffer;

        memset(buffer, 0, BUFF_MAX);
        if (recv(clientSocket, buffer, BUFF_MAX, 0) <= 0) break;
        msgContent = buffer;

        cout << YELLOW << "[>] " << myName << " -> " << targetName << RESET << endl;

        bool sent = false;
        stationLock.lock();
        for (int i = 0; i < MAX_STATIONS; i++) {
            if (stations[i].inUse && stations[i].stationID == targetName) {
                send(stations[i].connFD, myName.c_str(), myName.length(), 0);
                sleep(1); // Wait for packet separation
                send(stations[i].connFD, msgContent.c_str(), msgContent.length(), 0);
                sent = true;
                break;
            }
        }
        stationLock.unlock();

        if (!sent) {
            send(clientSocket, "Server", 6, 0);
            sleep(1);
            send(clientSocket, "User is OFFLINE.", 16, 0);
        }
    }

    close(clientSocket);
    
    // Disconnect handling
    int notifySock = socket(AF_INET, SOCK_DGRAM, 0);
    string alertMsg = "BROADCAST:" + myName + " left.";

    stationLock.lock();
    stations[slotID].inUse = false;
    for(int i=0; i<MAX_STATIONS; i++) {
        if (stations[i].inUse && stations[i].clientUdpPort > 0) {
            struct sockaddr_in targetAddr;
            targetAddr.sin_family = AF_INET;
            targetAddr.sin_port = htons(stations[i].clientUdpPort);
            targetAddr.sin_addr.s_addr = INADDR_ANY;
            
            sendto(notifySock, alertMsg.c_str(), alertMsg.length(), 0, 
                   (struct sockaddr*)&targetAddr, sizeof(targetAddr));
        }
    }
    stationLock.unlock();
    close(notifySock);
    cout << RED << "[-] " << myName << " Disconnected." << RESET << endl;
}

void runAcceptLoop(int serverSock) {
    while(serverRunning) {
        sockaddr_in clientAddr;
        socklen_t len = sizeof(clientAddr);
        int newFd = accept(serverSock, (struct sockaddr*)&clientAddr, &len);
        
        if (newFd >= 0) {
            stationLock.lock();
            for(int i=0; i<MAX_STATIONS; i++) {
                if (!stations[i].inUse) {
                    stations[i].connFD = newFd;
                    thread(handleStation, newFd, i).detach();
                    break;
                }
            }
            stationLock.unlock();
        }
    }
}

int main() {
    system("clear");
    printHeader("SERVER DASHBOARD");
    
    for(int i=0; i<MAX_STATIONS; i++) stations[i].inUse = false;

    thread udpThread(udpHeartbeatListener);
    udpThread.detach();

    int serverSock = socket(AF_INET, SOCK_STREAM, 0);
    int opt = 1;
    setsockopt(serverSock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    sockaddr_in serverAddr;
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(PORT_TCP);
    serverAddr.sin_addr.s_addr = INADDR_ANY;
    
    bind(serverSock, (struct sockaddr*)&serverAddr, sizeof(serverAddr));
    listen(serverSock, MAX_STATIONS);

    thread acceptThread(runAcceptLoop, serverSock);
    acceptThread.detach();

    int udpSenderSock = socket(AF_INET, SOCK_DGRAM, 0);
    string cmd;
    while(serverRunning) {
        getline(cin, cmd);
        if (cmd == "exit") break;
        if (cmd.find("broadcast:") == 0) {
            string msg = cmd.substr(10);
            string packet = "BROADCAST:" + msg;
            
            stationLock.lock();
            for(int i=0; i<MAX_STATIONS; i++) {
                if (stations[i].inUse && stations[i].clientUdpPort > 0) {
                    struct sockaddr_in targetAddr;
                    targetAddr.sin_family = AF_INET;
                    targetAddr.sin_port = htons(stations[i].clientUdpPort);
                    targetAddr.sin_addr.s_addr = INADDR_ANY;

                    sendto(udpSenderSock, packet.c_str(), packet.length(), 0,
                           (struct sockaddr*)&targetAddr, sizeof(targetAddr));
                }
            }
            stationLock.unlock();
            cout << MAGENTA << ">> Broadcast Sent." << RESET << endl;
        }
    }
    return 0;
}
