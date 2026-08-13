#pragma once

#include "resources.h"

class RenderPass;

struct Node
{
	struct Info
	{
		std::string name;
		std::vector<ResourceHandle> reads;
		std::vector<ResourceHandle> writes;
	};

	Info info;
	std::unique_ptr<RenderPass> pass;
	std::vector<VkImageMemoryBarrier> imageBarriers;
	std::vector<VkBufferMemoryBarrier> bufferBarriers;
	VkPipelineStageFlags srcStage{ 0 };
	VkPipelineStageFlags dstStage{ 0 };
};
