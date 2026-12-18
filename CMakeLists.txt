cmake_minimum_required(VERSION 3.16)
project(RakNet LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(RAKNET_BUILD_SAMPLES "Build examples" ON)

file(GLOB RAKNET_SOURCES CONFIGURE_DEPENDS "Source/*.cpp")
add_library(RakNet STATIC ${RAKNET_SOURCES})
target_include_directories(RakNet PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/Include")

add_library(RakNetServer STATIC ${RAKNET_SOURCES})
target_include_directories(RakNetServer PUBLIC "${CMAKE_CURRENT_SOURCE_DIR}/Include")
target_compile_definitions(RakNetServer PUBLIC SAMPSRV)

if(WIN32)
    target_link_libraries(RakNet PUBLIC ws2_32 winmm)
    target_link_libraries(RakNetServer PUBLIC ws2_32 winmm)
else()
    find_package(Threads REQUIRED)
    target_link_libraries(RakNet PUBLIC Threads::Threads)
    target_link_libraries(RakNetServer PUBLIC Threads::Threads)
endif()

if(RAKNET_BUILD_SAMPLES)
    function(raknet_sample name)
        add_executable(${name} ${ARGN})
        target_link_libraries(${name} PRIVATE RakNet)
    endfunction()

    function(raknet_server_sample name)
        add_executable(${name} ${ARGN}
            "Samples/Common/ServerHooks.cpp")
        target_link_libraries(${name} PRIVATE RakNetServer)
    endfunction()

    raknet_sample(BigPacketTest "Samples/BigPacketTest/BigPacketTest.cpp")
    raknet_sample(BitStream "Samples/BitStream/BitStreamSample.cpp")
    raknet_sample(DroppedConnectionTest "Samples/Dropped Connection Test/DroppedConnectionTest.cpp")
    raknet_sample(ReliableOrderedTest "Samples/Reliable Ordered Test/ReliableOrderedTest.cpp")
    raknet_sample(RPC "Samples/Remote Procedure Calls/RPC.cpp")
    raknet_server_sample(QueryServer "Samples/Query/server.cpp" "Samples/Query/Query.cpp")
    raknet_server_sample(RCONServer "Samples/RCON/server.cpp" "Samples/Query/Query.cpp")

    add_executable(HandshakeServer "Samples/Handshake/server.cpp")
    target_link_libraries(HandshakeServer PRIVATE RakNetServer)
    raknet_sample(HandshakeClient "Samples/Handshake/client.cpp")

    add_executable(QueryClient "Samples/Query/client.cpp")
    add_executable(RCONClient "Samples/RCON/client.cpp")
    if(WIN32)
        target_link_libraries(QueryClient PRIVATE ws2_32)
        target_link_libraries(RCONClient PRIVATE ws2_32)
    endif()
endif()
