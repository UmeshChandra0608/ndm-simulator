#include "ns3/core-module.h"
#include "ns3/network-module.h"
#include "ns3/internet-module.h"
#include "ns3/point-to-point-module.h"
#include "ns3/applications-module.h"
#include "ns3/flow-monitor-module.h"
#include "ns3/internet-apps-module.h"
#include "ns3/netanim-module.h"
#include "ns3/mobility-module.h"

#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>

using namespace ns3;

NS_LOG_COMPONENT_DEFINE("NetworkDefenseEnhanced");

static Ping::PingReport g_icmpReport;
static bool g_icmpReportReceived = false;

static void
IcmpReportCallback(const Ping::PingReport& report)
{
    g_icmpReport = report;
    g_icmpReportReceived = true;
}

int
main(int argc, char* argv[])
{
    const std::string scenario = "ENHANCED";

    // =========================================================
    // 1. CREATE EIGHT NODES
    // =========================================================

    NodeContainer nodes;
    nodes.Create(8);

    // Node 0: Normal TCP client
    // Node 1: Normal UDP client
    // Node 2: TCP connection-attempt source
    // Node 3: ICMP flood source
    // Node 4: UDP flood source
    // Node 5: Port scanner
    // Node 6: Router
    // Node 7: Server

    const uint32_t routerId = 6;
    const uint32_t serverId = 7;

    // =========================================================
    // 2. CREATE NETWORK LINKS
    // =========================================================

    PointToPointHelper p2p;
    p2p.SetDeviceAttribute("DataRate", StringValue("5Mbps"));
    p2p.SetChannelAttribute("Delay", StringValue("2ms"));

    NetDeviceContainer tcpLink =
        p2p.Install(nodes.Get(0), nodes.Get(routerId));

    NetDeviceContainer udpLink =
        p2p.Install(nodes.Get(1), nodes.Get(routerId));

    NetDeviceContainer tcpAttemptLink =
        p2p.Install(nodes.Get(2), nodes.Get(routerId));

    NetDeviceContainer icmpLink =
        p2p.Install(nodes.Get(3), nodes.Get(routerId));

    NetDeviceContainer udpFloodLink =
        p2p.Install(nodes.Get(4), nodes.Get(routerId));

    NetDeviceContainer portScanLink =
        p2p.Install(nodes.Get(5), nodes.Get(routerId));

    NetDeviceContainer serverLink =
        p2p.Install(nodes.Get(routerId), nodes.Get(serverId));

    // Install the Internet stack on all eight nodes.
    InternetStackHelper internet;
    internet.Install(nodes);

    // =========================================================
    // 3. ASSIGN IP ADDRESSES
    // =========================================================

    Ipv4AddressHelper address;

    address.SetBase("10.1.1.0", "255.255.255.0");
    address.Assign(tcpLink);

    address.SetBase("10.1.2.0", "255.255.255.0");
    address.Assign(udpLink);

    address.SetBase("10.1.3.0", "255.255.255.0");
    address.Assign(tcpAttemptLink);

    address.SetBase("10.1.4.0", "255.255.255.0");
    Ipv4InterfaceContainer icmpInterfaces =
        address.Assign(icmpLink);

    address.SetBase("10.1.5.0", "255.255.255.0");
    address.Assign(udpFloodLink);

    address.SetBase("10.1.6.0", "255.255.255.0");
    address.Assign(portScanLink);

    address.SetBase("10.1.7.0", "255.255.255.0");
    Ipv4InterfaceContainer serverInterfaces =
        address.Assign(serverLink);

    // Calculate routes between all networks.
    Ipv4GlobalRoutingHelper::PopulateRoutingTables();

    // =========================================================
    // 4. INSTALL SERVER APPLICATIONS
    // =========================================================

    const uint16_t tcpPort = 5000;
    const uint16_t udpPort = 6000;
    const uint16_t udpFloodPort = 6001;

    Address tcpAddress(
        InetSocketAddress(serverInterfaces.GetAddress(1), tcpPort));

    Address udpAddress(
        InetSocketAddress(serverInterfaces.GetAddress(1), udpPort));

    Address udpFloodAddress(
        InetSocketAddress(serverInterfaces.GetAddress(1), udpFloodPort));

    PacketSinkHelper tcpSink(
        "ns3::TcpSocketFactory", tcpAddress);

    PacketSinkHelper udpSink(
        "ns3::UdpSocketFactory", udpAddress);

    PacketSinkHelper udpFloodSink(
        "ns3::UdpSocketFactory", udpFloodAddress);

    ApplicationContainer tcpServer =
        tcpSink.Install(nodes.Get(serverId));

    ApplicationContainer udpServer =
        udpSink.Install(nodes.Get(serverId));

    ApplicationContainer udpFloodServer =
        udpFloodSink.Install(nodes.Get(serverId));

    tcpServer.Start(Seconds(0.5));
    udpServer.Start(Seconds(0.5));
    udpFloodServer.Start(Seconds(0.5));

    tcpServer.Stop(Seconds(11.0));
    udpServer.Stop(Seconds(11.0));
    udpFloodServer.Stop(Seconds(11.0));

    // =========================================================
    // 5. CONFIGURE NETANIM POSITIONS
    // =========================================================

    MobilityHelper mobility;
    mobility.SetMobilityModel(
        "ns3::ConstantPositionMobilityModel");

    mobility.Install(nodes);

    // Six traffic sources arranged vertically on the left.
    AnimationInterface::SetConstantPosition(
        nodes.Get(0), 1.0, 18.0);

    AnimationInterface::SetConstantPosition(
        nodes.Get(1), 1.0, 12.0);

    AnimationInterface::SetConstantPosition(
        nodes.Get(2), 1.0, 6.0);

    AnimationInterface::SetConstantPosition(
        nodes.Get(3), 1.0, 0.0);

    AnimationInterface::SetConstantPosition(
        nodes.Get(4), 1.0, -6.0);

    AnimationInterface::SetConstantPosition(
        nodes.Get(5), 1.0, -12.0);

    AnimationInterface::SetConstantPosition(
        nodes.Get(routerId), 10.0, 3.0);

    AnimationInterface::SetConstantPosition(
        nodes.Get(serverId), 19.0, 3.0);

    // Create the animation file.
    AnimationInterface animation(
        "network-defense-enhanced-animation.xml");

    // =========================================================
    // 6. NODE DESCRIPTIONS AND COLOURS
    // =========================================================

    animation.UpdateNodeDescription(
        nodes.Get(0), "TCP CLIENT :5000");

    animation.UpdateNodeDescription(
        nodes.Get(1), "UDP CLIENT :6000");

    animation.UpdateNodeDescription(
        nodes.Get(2), "TCP ATTEMPTS");

    animation.UpdateNodeDescription(
        nodes.Get(3), "ICMP FLOOD");

    animation.UpdateNodeDescription(
        nodes.Get(4), "UDP FLOOD :6001");

    animation.UpdateNodeDescription(
        nodes.Get(5), "PORT SCAN");

    animation.UpdateNodeDescription(
        nodes.Get(routerId), "ROUTER");

    animation.UpdateNodeDescription(
        nodes.Get(serverId), "SERVER");

    // Each source has a different colour.
    animation.UpdateNodeColor(nodes.Get(0), 40, 120, 220);
    animation.UpdateNodeColor(nodes.Get(1), 40, 170, 100);
    animation.UpdateNodeColor(nodes.Get(2), 240, 140, 30);
    animation.UpdateNodeColor(nodes.Get(3), 150, 80, 200);
    animation.UpdateNodeColor(nodes.Get(4), 220, 60, 60);
    animation.UpdateNodeColor(nodes.Get(5), 140, 100, 60);

    animation.UpdateNodeColor(nodes.Get(routerId), 230, 170, 40);
    animation.UpdateNodeColor(nodes.Get(serverId), 180, 40, 40);

    // Make the router and server slightly larger.
    for (uint32_t i = 0; i < 6; ++i)
    {
        animation.UpdateNodeSize(nodes.Get(i), 2.0, 2.0);
    }

    animation.UpdateNodeSize(nodes.Get(routerId), 2.8, 2.8);
    animation.UpdateNodeSize(nodes.Get(serverId), 2.8, 2.8);

    // =========================================================
    // 7. LINK DESCRIPTIONS
    // =========================================================

    animation.UpdateLinkDescription(
        nodes.Get(0), nodes.Get(routerId),
        "TCP :5000");

    animation.UpdateLinkDescription(
        nodes.Get(1), nodes.Get(routerId),
        "UDP :6000");

    animation.UpdateLinkDescription(
        nodes.Get(2), nodes.Get(routerId),
        "TCP ATTEMPTS");

    animation.UpdateLinkDescription(
        nodes.Get(3), nodes.Get(routerId),
        "ICMP ECHO");

    animation.UpdateLinkDescription(
        nodes.Get(4), nodes.Get(routerId),
        "UDP FLOOD :6001");

    animation.UpdateLinkDescription(
        nodes.Get(5), nodes.Get(routerId),
        "SCAN :5000-5019");

    animation.UpdateLinkDescription(
        nodes.Get(routerId), nodes.Get(serverId),
        "TO SERVER");

    animation.EnablePacketMetadata(true);
    animation.SetStartTime(Seconds(0.0));
    animation.SetStopTime(Seconds(12.0));

    // =========================================================
    // 8. NORMAL TCP TRAFFIC - NODE 0
    // =========================================================

    BulkSendHelper normalTcp(
        "ns3::TcpSocketFactory", tcpAddress);

    normalTcp.SetAttribute(
        "MaxBytes", UintegerValue(0));

    normalTcp.SetAttribute(
        "SendSize", UintegerValue(1024));

    ApplicationContainer normalTcpApp =
        normalTcp.Install(nodes.Get(0));

    normalTcpApp.Start(Seconds(2.0));
    normalTcpApp.Stop(Seconds(10.0));

    // =========================================================
    // 9. NORMAL UDP TRAFFIC - NODE 1
    // =========================================================

    OnOffHelper normalUdp(
        "ns3::UdpSocketFactory", udpAddress);

    normalUdp.SetAttribute(
        "DataRate", StringValue("1Mbps"));

    normalUdp.SetAttribute(
        "PacketSize", UintegerValue(1024));

    normalUdp.SetAttribute(
        "OnTime",
        StringValue("ns3::ConstantRandomVariable[Constant=1]"));

    normalUdp.SetAttribute(
        "OffTime",
        StringValue("ns3::ConstantRandomVariable[Constant=0]"));

    ApplicationContainer normalUdpApp =
        normalUdp.Install(nodes.Get(1));

    normalUdpApp.Start(Seconds(2.0));
    normalUdpApp.Stop(Seconds(10.0));

    // =========================================================
    // 10. TCP CONNECTION-ATTEMPT PATTERN - NODE 2
    // =========================================================

    // Twenty repeated short TCP connection attempts.
    for (uint32_t i = 0; i < 20; ++i)
    {
        BulkSendHelper tcpAttempt(
            "ns3::TcpSocketFactory", tcpAddress);

        tcpAttempt.SetAttribute(
            "MaxBytes", UintegerValue(1));

        ApplicationContainer attemptApp =
            tcpAttempt.Install(nodes.Get(2));

        attemptApp.Start(
            Seconds(3.0 + i * 0.1));

        attemptApp.Stop(Seconds(8.5));
    }

    // =========================================================
    // 11. ICMP ECHO REQUEST FLOOD PATTERN - NODE 3
    // =========================================================

    PingHelper ping(
        serverInterfaces.GetAddress(1));

    ping.SetAttribute(
        "Interval", TimeValue(MilliSeconds(10)));

    ping.SetAttribute(
        "Size", UintegerValue(1024));

    ping.SetAttribute(
        "Count", UintegerValue(600));

    ApplicationContainer pingApp =
        ping.Install(nodes.Get(3));

    pingApp.Get(0)->TraceConnectWithoutContext(
        "Report", MakeCallback(&IcmpReportCallback));

    pingApp.Start(Seconds(3.0));
    pingApp.Stop(Seconds(9.0));

    // =========================================================
    // 12. UDP FLOOD PATTERN - NODE 4
    // =========================================================

    OnOffHelper udpFlood(
        "ns3::UdpSocketFactory", udpFloodAddress);

    udpFlood.SetAttribute(
        "DataRate", StringValue("2Mbps"));

    udpFlood.SetAttribute(
        "PacketSize", UintegerValue(1024));

    udpFlood.SetAttribute(
        "OnTime",
        StringValue("ns3::ConstantRandomVariable[Constant=1]"));

    udpFlood.SetAttribute(
        "OffTime",
        StringValue("ns3::ConstantRandomVariable[Constant=0]"));

    ApplicationContainer udpFloodApp =
        udpFlood.Install(nodes.Get(4));

    udpFloodApp.Start(Seconds(3.0));
    udpFloodApp.Stop(Seconds(9.0));

    // =========================================================
    // 13. TCP PORT SCAN PATTERN - NODE 5
    // =========================================================

    // Attempt TCP connections to ports 5000 through 5019.
    for (uint16_t port = 5000; port < 5020; ++port)
    {
        Address scanAddress(
            InetSocketAddress(
                serverInterfaces.GetAddress(1), port));

        BulkSendHelper scanClient(
            "ns3::TcpSocketFactory", scanAddress);

        scanClient.SetAttribute(
            "MaxBytes", UintegerValue(1));

        ApplicationContainer scanApp =
            scanClient.Install(nodes.Get(5));

        scanApp.Start(
            Seconds(3.0 + (port - 5000) * 0.15));

        scanApp.Stop(Seconds(8.5));
    }

    // =========================================================
    // 14. FLOWMONITOR AND SIMULATION
    // =========================================================

    FlowMonitorHelper flowHelper;
    Ptr<FlowMonitor> monitor =
        flowHelper.InstallAll();

    Simulator::Stop(Seconds(12.0));
    Simulator::Run();

    monitor->CheckForLostPackets();

    // =========================================================
    // 15. EXPORT FLOWMONITOR XML
    // =========================================================

    const std::string xmlName =
        "network-defense-enhanced.flowmon";

    monitor->SerializeToXmlFile(
        xmlName, true, true);

    // =========================================================
    // 16. EXPORT FLOW DATA TO CSV
    // =========================================================

    const std::string csvName =
        "network-defense-enhanced.csv";

    Ptr<Ipv4FlowClassifier> classifier =
        DynamicCast<Ipv4FlowClassifier>(
            flowHelper.GetClassifier());

    std::ofstream csv(csvName);

    csv << "scenario,flow_id,source,destination,protocol,"
           "source_port,destination_port,tx_packets,rx_packets,"
           "lost_packets,tx_bytes,rx_bytes,throughput_mbps,"
           "mean_delay_ms,packet_loss_percent\n";

    auto stats = monitor->GetFlowStats();

    for (const auto& entry : stats)
    {
        uint32_t flowId = entry.first;
        const auto& flow = entry.second;

        auto tuple = classifier->FindFlow(flowId);

        std::string protocol =
            (tuple.protocol == 6) ? "TCP" :
            (tuple.protocol == 17) ? "UDP" :
            (tuple.protocol == 1) ? "ICMP" : "OTHER";

        double duration =
            (flow.timeLastRxPacket -
             flow.timeFirstRxPacket).GetSeconds();

        double throughput = 0.0;

        if (flow.rxPackets > 0 && duration > 0)
        {
            throughput =
                (flow.rxBytes * 8.0) /
                (duration * 1000000.0);
        }

        double meanDelay = 0.0;

        if (flow.rxPackets > 0)
        {
            meanDelay =
                (flow.delaySum.GetSeconds() /
                 flow.rxPackets) * 1000.0;
        }

        double packetLoss = 0.0;

        if (flow.txPackets > 0)
        {
            packetLoss =
                (static_cast<double>(flow.lostPackets) /
                 flow.txPackets) * 100.0;
        }

        csv << scenario << ","
            << flowId << ","
            << tuple.sourceAddress << ","
            << tuple.destinationAddress << ","
            << protocol << ","
            << tuple.sourcePort << ","
            << tuple.destinationPort << ","
            << flow.txPackets << ","
            << flow.rxPackets << ","
            << flow.lostPackets << ","
            << flow.txBytes << ","
            << flow.rxBytes << ","
            << std::fixed << std::setprecision(6)
            << throughput << ","
            << meanDelay << ","
            << packetLoss << "\n";
    }

    // Add a separate PingReport summary row for ICMP.
    // FlowMonitor records and this summary are different measurements.
    if (g_icmpReportReceived)
    {
        uint32_t txPackets =
            g_icmpReport.m_transmitted;

        uint32_t rxPackets =
            g_icmpReport.m_received;

        uint32_t lostPackets =
            (txPackets > rxPackets)
                ? txPackets - rxPackets
                : 0;

        double packetLoss = 0.0;

        if (txPackets > 0)
        {
            packetLoss =
                (static_cast<double>(lostPackets) /
                 txPackets) * 100.0;
        }

        const uint64_t icmpPacketBytes =
            1024 + 8 + 20;

        uint64_t txBytes =
            txPackets * icmpPacketBytes;

        uint64_t rxBytes =
            rxPackets * icmpPacketBytes;

        double duration =
            g_icmpReport.m_duration.GetSeconds();

        double throughput = 0.0;

        if (duration > 0)
        {
            throughput =
                (rxBytes * 8.0) /
                (duration * 1000000.0);
        }

        csv << scenario << ","
            << 0 << ","
            << icmpInterfaces.GetAddress(0) << ","
            << serverInterfaces.GetAddress(1) << ","
            << "ICMP" << ","
            << 0 << ","
            << 0 << ","
            << txPackets << ","
            << rxPackets << ","
            << lostPackets << ","
            << txBytes << ","
            << rxBytes << ","
            << std::fixed << std::setprecision(6)
            << throughput << ","
            << g_icmpReport.m_rttAvg << ","
            << packetLoss << "\n";
    }

    csv.close();

    // =========================================================
    // 17. PRINT SIMULATION SUMMARY
    // =========================================================

    std::cout << "\n========================================\n";
    std::cout << " ENHANCED NETWORK DEFENSE SIMULATION\n";
    std::cout << "========================================\n";

    std::cout << "Scenario: " << scenario << "\n";
    std::cout << "Total nodes: " << nodes.GetN() << "\n";
    std::cout << "Traffic sources: 6\n";
    std::cout << "Router node ID: " << routerId << "\n";
    std::cout << "Server node ID: " << serverId << "\n";
    std::cout << "FlowMonitor records: " << stats.size() << "\n";

    if (g_icmpReportReceived)
    {
        std::cout << "ICMP transmitted: "
                  << g_icmpReport.m_transmitted << "\n";

        std::cout << "ICMP received: "
                  << g_icmpReport.m_received << "\n";

        std::cout << "ICMP average RTT: "
                  << g_icmpReport.m_rttAvg << " ms\n";
    }
    else
    {
        std::cout << "ICMP report was not received.\n";
    }

    std::cout << "CSV file: " << csvName << "\n";
    std::cout << "FlowMonitor file: " << xmlName << "\n";
    std::cout << "NetAnim file: network-defense-enhanced-animation.xml\n";

    std::cout << "========================================\n";

    Simulator::Destroy();

    return 0;
}
