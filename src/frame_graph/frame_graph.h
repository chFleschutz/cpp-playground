#pragma once

#include "resources.h"
#include "render_pass.h"
#include "resource_pool.h"

// Hash function for ResourceHandle to be used in unordered_map
namespace std
{
	template<>
	struct hash<ResourceHandle>
	{
		auto operator()(const ResourceHandle& handle) const noexcept -> size_t
		{
			return std::hash<uint32_t>()(handle.handle);
		}
	};
}

class FrameGraph
{
public:
	template<typename T, typename... Args>
		requires std::derived_from<T, RenderPass>&& std::constructible_from<T, ResourcePool&, Args...>
	auto add(Args&&... args) -> T&
	{
		auto nodeHandle = m_pool.addNode(std::make_unique<T>(m_pool, std::forward<Args>(args)...));
		m_nodes.emplace_back(nodeHandle);
		return static_cast<T&>(*m_pool.node(nodeHandle).pass);
	}

	void compile()
	{
		resolveReferences();

		auto graph = buildDependencyGraph();

		m_nodes = topologicalSort(graph);

		// TODO: Compute resource lifetimes for aliasing

		createResources();

		generateBarriers();

	}

	void execute()
	{
		for (auto& nodeHandle : m_nodes)
		{
			auto& node = m_pool.node(nodeHandle);

			placeBarriers(node);

			node.pass->execute();
		}
	}

	void printInfo()
	{
		std::println("FrameGraph Info:");
		std::println("Nodes:");
		for (size_t i = 0; i < m_pool.m_nodes.size(); ++i)
		{
			const auto& node = m_pool.m_nodes[i];
			std::println("  [{}] {}", i, node.info.name);
		}
		std::println("Resources:");
		for (size_t i = 0; i < m_pool.m_resources.size(); ++i)
		{
			const auto& resource = m_pool.m_resources[i];
			if (std::holds_alternative<BufferInfo>(resource.info))
			{
				const auto& info = std::get<BufferInfo>(resource.info);
				std::println("  [{}] {:<12} (Buffer,    handle: [{}])", i, resource.name, info.handle.handle);
			}
			else if (std::holds_alternative<TextureInfo>(resource.info))
			{
				const auto& info = std::get<TextureInfo>(resource.info);
				std::println("  [{}] {:<12} (Texture,   handle: [{}])", i, resource.name, info.handle.handle);
			}
			else if (std::holds_alternative<ReferenceInfo>(resource.info))
			{
				const auto& info = std::get<ReferenceInfo>(resource.info);
				std::println("  [{}] {:<12} (Reference, handle: [{}])", i, resource.name, info.handle.handle);
			}
		}
	}

private:
	void resolveReferences()
	{
		for (auto& resource : m_pool.m_resources)
		{
			if (!std::holds_alternative<ReferenceInfo>(resource.info))
				continue;

			// Find the referenced resource by name
			auto& info = std::get<ReferenceInfo>(resource.info);
			for (size_t i = 0; i < m_pool.m_resources.size(); ++i)
			{
				const auto& other = m_pool.m_resources[i];
				if (std::holds_alternative<ReferenceInfo>(other.info))
					continue;

				if (other.name == resource.name)
				{
					info.handle = ResourceHandle{ static_cast<uint32_t>(i) };
					break;
				}
			}

			if (!info.handle.isValid())
			{
				std::println("Error: Unable to resolve reference for resource '{}'", resource.name);
			}
		}
	}

	auto buildDependencyGraph() -> std::vector<std::vector<NodeHandle>>
	{
		// Register producers
		std::unordered_map<ResourceHandle, NodeHandle> producers;
		for (const auto& nodeHandle : m_nodes)
		{
			auto& node = m_pool.node(nodeHandle);
			for (auto& write : node.info.writes)
			{
				const auto& resource = m_pool.resource(write);
				if (!std::holds_alternative<ReferenceInfo>(resource.info))
				{
					producers[write] = nodeHandle;
				}
			}
		}

		// Build adjacency list
		std::vector<std::vector<NodeHandle>> adjacency(m_nodes.size());

		// Link write -> write dependencies
		for (const auto& nodeHandle : m_nodes)
		{
			auto& node = m_pool.node(nodeHandle);

			for (auto& write : node.info.writes)
			{
				const auto& resource = m_pool.resource(write);
				if (!std::holds_alternative<ReferenceInfo>(resource.info))
					continue;

				const auto& refInfo = std::get<ReferenceInfo>(resource.info);
				auto producer = producers.find(refInfo.handle);
				if (producer == producers.end())
					continue;

				if (nodeHandle != producer->second)
				{
					adjacency[nodeHandle.handle].emplace_back(producer->second);
					producers[refInfo.handle] = nodeHandle; // Update producer to the latest writer
				}
			}
		}

		// Link write -> read dependencies
		for (const auto& nodeHandle : m_nodes)
		{
			auto& node = m_pool.node(nodeHandle);
			for (auto& read : node.info.reads)
			{
				const auto& resource = m_pool.resource(read);
				if (!std::holds_alternative<ReferenceInfo>(resource.info))
					continue;

				const auto& refInfo = std::get<ReferenceInfo>(resource.info);
				auto producer = producers.find(refInfo.handle);
				if (producer == producers.end())
					continue;

				if (nodeHandle != producer->second)
				{
					adjacency[nodeHandle.handle].emplace_back(producer->second);
				}
			}
		}

		return adjacency;
	}

	auto topologicalSort(const std::vector<std::vector<NodeHandle>>& adjacency) -> std::vector<NodeHandle>
	{
		// Kahn's algorithm

		std::vector<size_t> inDegree(m_nodes.size(), 0);
		for (const auto& edges : adjacency)
		{
			for (const auto& target : edges)
			{
				inDegree[target.handle]++;
			}
		}

		std::queue<NodeHandle> queue;

		// Enqueue all nodes with no dependencies
		for (size_t i = 0; i < inDegree.size(); ++i)
		{
			if (inDegree[i] == 0)
			{
				queue.emplace(NodeHandle{ static_cast<uint32_t>(i) });
			}
		}

		std::vector<NodeHandle> sortedNodes;
		sortedNodes.reserve(m_nodes.size());

		while (!queue.empty())
		{
			auto nodeHandle = queue.front();
			queue.pop();

			sortedNodes.emplace_back(nodeHandle);
			for (const auto& neighbor : adjacency[nodeHandle.handle])
			{
				inDegree[neighbor.handle]--;
				if (inDegree[neighbor.handle] == 0)
				{
					queue.emplace(neighbor);
				}
			}
		}

		if (sortedNodes.size() != m_nodes.size())
			std::println("Error: Cycle detected in FrameGraph!");

		// reverse to get correct order
		std::reverse(sortedNodes.begin(), sortedNodes.end());
		return sortedNodes;
	}

	void createResources()
	{
		// Accumulate usage flags
		for (const auto& resource : m_pool.m_resources)
		{
			if (!std::holds_alternative<ReferenceInfo>(resource.info))
				continue;

			auto& info = std::get<ReferenceInfo>(resource.info);
			auto& actualResource = m_pool.resource(info.handle);

			if (std::holds_alternative<TextureInfo>(actualResource.info))
			{
				auto& textureInfo = std::get<TextureInfo>(actualResource.info);
				textureInfo.usage |= toImageUsage(resource.usage);
			}
			else if (std::holds_alternative<BufferInfo>(actualResource.info))
			{
				auto& bufferInfo = std::get<BufferInfo>(actualResource.info);
				bufferInfo.usage |= toBufferUsage(resource.usage);
			}
		}

		// Create actual resources
		for (auto& resource : m_pool.m_resources)
		{
			if (std::holds_alternative<ReferenceInfo>(resource.info))
				continue;
			if (std::holds_alternative<TextureInfo>(resource.info))
			{
				auto& textureInfo = std::get<TextureInfo>(resource.info);
				textureInfo.handle = m_pool.createImage(textureInfo);
			}
			else if (std::holds_alternative<BufferInfo>(resource.info))
			{
				auto& bufferInfo = std::get<BufferInfo>(resource.info);
				bufferInfo.handle = m_pool.createBuffer(bufferInfo);
			}
		}
	}

	void generateBarriers()
	{
		struct ResourceUsage
		{
			ResourceHandle resource{};
			VkImageLayout currentLayout{ VK_IMAGE_LAYOUT_UNDEFINED };
		};
		std::unordered_map<ResourceHandle, ResourceUsage> resourceUsages;

		// Nodes are already sorted in execution order
		for (auto& nodeHandle : m_nodes)
		{
			auto& node = m_pool.node(nodeHandle);

			for (auto read : node.info.reads)
			{
				const auto& actualResource = m_pool.actualResource(read);
				const auto& lastUsage = resourceUsages[m_pool.actualHandle(read)];
				if (lastUsage.resource.isValid())
				{
					const auto& srcResource = m_pool.resource(lastUsage.resource);
					const auto& dstResource = m_pool.resource(read);
					addBarrier(node, srcResource, dstResource, actualResource);
				}
			}

			for (auto write : node.info.writes)
			{
				auto actualResourceHandle = m_pool.actualHandle(write);
				const auto& actualResource = m_pool.resource(actualResourceHandle);
				const auto& lastUsage = resourceUsages[actualResourceHandle];
				if (lastUsage.resource.isValid())
				{
					const auto& srcResource = m_pool.resource(lastUsage.resource);
					const auto& dstResource = m_pool.resource(write);
					addBarrier(node, srcResource, dstResource, actualResource);
				}

				// Update resource usage
				resourceUsages[actualResourceHandle] = ResourceUsage{
					.resource = write,
					.currentLayout = node.imageBarriers.empty() ? VK_IMAGE_LAYOUT_UNDEFINED : node.imageBarriers.back().newLayout,
				};
			}
		}
	}

	void addBarrier(Node& node, const Resource& srcResource, const Resource& dstResource, const Resource& actualResource)
	{
		auto srcAccessInfo = toAccessInfo(srcResource.usage);
		auto dstAccessInfo = toAccessInfo(dstResource.usage);

		node.srcStage |= srcAccessInfo.stage;
		node.dstStage |= dstAccessInfo.stage;

		if (std::holds_alternative<BufferInfo>(actualResource.info))
		{
			const auto& bufferInfo = std::get<BufferInfo>(actualResource.info);
			auto& buffer = m_pool.buffer(bufferInfo.handle);
			VkBufferMemoryBarrier barrier{
				.sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER,
				.srcAccessMask = srcAccessInfo.access,
				.dstAccessMask = dstAccessInfo.access,
				.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
				.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
				//.buffer = buffer.buffer,
				//.offset = 0,
				//.size = buffer.size,
			};
			node.bufferBarriers.emplace_back(barrier);
		}
		else if (std::holds_alternative<TextureInfo>(actualResource.info))
		{
			const auto& textureInfo = std::get<TextureInfo>(actualResource.info);
			auto& image = m_pool.image(textureInfo.handle);
			VkImageMemoryBarrier barrier{
				.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
				.srcAccessMask = srcAccessInfo.access,
				.dstAccessMask = dstAccessInfo.access,
				.oldLayout = srcAccessInfo.layout,
				.newLayout = dstAccessInfo.layout,
				.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
				.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
				//.image = image.image,
				//.subresourceRange = VkImageSubresourceRange{
				//	.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
				//	.baseMipLevel = 0,
				//	.levelCount = 1,
				//	.baseArrayLayer = 0,
				//	.layerCount = 1,
				//}
			};
			node.imageBarriers.emplace_back(barrier);
		}
	}

	void placeBarriers(Node& node)
	{
		// Place barriers for this node
		//node.bufferBarriers
		//node.imageBarriers
	}

	ResourcePool m_pool;
	std::vector<NodeHandle> m_nodes; // Sorted in execution order
};
