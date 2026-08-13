
add_executable(cpp-playground)

target_precompile_headers(cpp-playground PRIVATE "pch.h")
target_compile_definitions(${PROJECT_NAME} PRIVATE WORKING_DIRECTORY="${PROJECT_SOURCE_DIR}")

target_link_libraries(cpp-playground 
    PUBLIC 
        Vulkan::Vulkan
)

target_sources(cpp-playground 
    PUBLIC
        FILE_SET HEADERS
        BASE_DIRS "${CMAKE_CURRENT_SOURCE_DIR}"
        FILES
            "pch.h"
            "utils/ThreadSafeQueue.h"
            "utils/Timer.h"
            "utils/TypeName.h"
            "utils/vector.h"
            "comms/ActionSink.h"
            "comms/Actions.h"
            "comms/Dispatcher.h"
            "app/Editor.h"
            "app/Network.h"
            "app/Sim.h"
            "app/Ui.h"
            "math/si.h"
            "frame_graph/frame_graph.h"
            "frame_graph/node.h"
            "frame_graph/render_pass.h"
            "frame_graph/resource_pool.h"
            "frame_graph/resource_pool.h"
            "frame_graph/resources.h"
    PRIVATE
        "main.cpp"
)


