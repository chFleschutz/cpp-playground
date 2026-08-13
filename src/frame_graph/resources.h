#pragma once

struct Buffer
{
};

struct Image
{
};


// Handles

struct FGHandle
{
	uint32_t handle{ std::numeric_limits<uint32_t>::max() };
	[[nodiscard]] auto isValid() const -> bool { return handle != std::numeric_limits<uint32_t>::max(); }
	[[nodiscard]] auto operator==(const FGHandle& other) const -> bool { return handle == other.handle; }
};

struct NodeHandle : FGHandle {};
struct ResourceHandle : FGHandle {};
struct BufferHandle : FGHandle {};
struct TextureHandle : FGHandle {};

// Resources

enum class ResourceUsage
{
	None,

	ColorAttachment,
	DepthStencilAttachment,
	FragmentReadSampled,

	ComputeReadStorage,
	ComputeWriteStorage,
	ComputeReadSampled,

	TransferSrc,
	TransferDst,
	Present,
};

struct BufferInfo
{
	VkDeviceSize size;
	VkBufferUsageFlags usage;
	BufferHandle handle;
};

struct TextureInfo
{
	VkFormat format;
	VkExtent2D extent;
	uint32_t mipLevels;
	VkImageUsageFlags usage;
	TextureHandle handle;
};

struct ReferenceInfo
{
	ResourceHandle handle;
};

using ResourceInfo = std::variant<BufferInfo, TextureInfo, ReferenceInfo>;

struct Resource
{
	std::string name;
	ResourceUsage usage;
	ResourceInfo info;
};




struct VulkanAccessInfo
{
	VkPipelineStageFlags stage;
	VkAccessFlags access;
	VkImageLayout layout;
};

auto toAccessInfo(ResourceUsage usage) -> VulkanAccessInfo
{
	switch (usage)
	{
	default:
	case ResourceUsage::None:
		return VulkanAccessInfo{
			.stage = 0,
			.access = 0,
			.layout = VK_IMAGE_LAYOUT_UNDEFINED
		};
	case ResourceUsage::ColorAttachment:
		return VulkanAccessInfo{
			.stage = VK_PIPELINE_STAGE_COLOR_ATTACHMENT_OUTPUT_BIT,
			.access = VK_ACCESS_COLOR_ATTACHMENT_WRITE_BIT,
			.layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL
		};
	case ResourceUsage::DepthStencilAttachment:
		return VulkanAccessInfo{
			.stage = VK_PIPELINE_STAGE_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_LATE_FRAGMENT_TESTS_BIT,
			.access = VK_ACCESS_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
			.layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL
		};
	case ResourceUsage::FragmentReadSampled:
		return VulkanAccessInfo{
			.stage = VK_PIPELINE_STAGE_FRAGMENT_SHADER_BIT,
			.access = VK_ACCESS_SHADER_READ_BIT,
			.layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
		};
	case ResourceUsage::ComputeReadStorage:
		return VulkanAccessInfo{
			.stage = VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
			.access = VK_ACCESS_SHADER_READ_BIT,
			.layout = VK_IMAGE_LAYOUT_GENERAL
		};
	case ResourceUsage::ComputeWriteStorage:
		return VulkanAccessInfo{
			.stage = VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
			.access = VK_ACCESS_SHADER_WRITE_BIT,
			.layout = VK_IMAGE_LAYOUT_GENERAL
		};
	case ResourceUsage::ComputeReadSampled:
		return VulkanAccessInfo{
			.stage = VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,
			.access = VK_ACCESS_SHADER_READ_BIT,
			.layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
		};
	case ResourceUsage::TransferSrc:
		return VulkanAccessInfo{
			.stage = VK_PIPELINE_STAGE_TRANSFER_BIT,
			.access = VK_ACCESS_TRANSFER_READ_BIT,
			.layout = VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL
		};
	case ResourceUsage::TransferDst:
		return VulkanAccessInfo{
			.stage = VK_PIPELINE_STAGE_TRANSFER_BIT,
			.access = VK_ACCESS_TRANSFER_WRITE_BIT,
			.layout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL
		};
	case ResourceUsage::Present:
		return VulkanAccessInfo{
			.stage = VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT,
			.access = 0,
			.layout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR
		};
	}
}

auto toImageUsage(ResourceUsage usage) -> VkImageUsageFlags
{
	switch (usage)
	{
	case ResourceUsage::ColorAttachment:
		return VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT;
	case ResourceUsage::DepthStencilAttachment:
		return VK_IMAGE_USAGE_DEPTH_STENCIL_ATTACHMENT_BIT;
	case ResourceUsage::FragmentReadSampled:
		return VK_IMAGE_USAGE_SAMPLED_BIT;
	case ResourceUsage::ComputeReadStorage:
	case ResourceUsage::ComputeWriteStorage:
		return VK_IMAGE_USAGE_STORAGE_BIT;
	case ResourceUsage::ComputeReadSampled:
		return VK_IMAGE_USAGE_SAMPLED_BIT;
	case ResourceUsage::TransferSrc:
		return VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
	case ResourceUsage::TransferDst:
		return VK_IMAGE_USAGE_TRANSFER_DST_BIT;
	case ResourceUsage::Present:
		return VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT; // Typically also a color attachment
	default:
		return 0;
	}
}

auto toBufferUsage(ResourceUsage usage) -> VkBufferUsageFlags
{
	switch (usage)
	{
	case ResourceUsage::ComputeReadStorage:
	case ResourceUsage::ComputeWriteStorage:
		return VK_BUFFER_USAGE_STORAGE_BUFFER_BIT;
	case ResourceUsage::TransferSrc:
		return VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
	case ResourceUsage::TransferDst:
		return VK_BUFFER_USAGE_TRANSFER_DST_BIT;
	default:
		return 0;
	}
}