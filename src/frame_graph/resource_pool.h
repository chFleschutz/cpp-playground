#pragma once

#include "node.h"
#include "render_pass.h"
#include "resources.h"

class ResourcePool
{
	friend class FrameGraph;

public:
	[[nodiscard]] auto node(NodeHandle handle) -> Node&
	{
		assert(handle.isValid());
		assert(handle.handle < m_nodes.size());
		return m_nodes[handle.handle];
	}

	[[nodiscard]] auto resource(ResourceHandle handle) -> Resource&
	{
		assert(handle.isValid());
		assert(handle.handle < m_resources.size());
		return m_resources[handle.handle];
	}

	[[nodiscard]] auto actualResource(ResourceHandle handle) -> Resource&
	{
		assert(handle.isValid());
		auto& resource = m_resources[handle.handle];
		if (!std::holds_alternative<ReferenceInfo>(resource.info))
			return resource;

		const auto& refInfo = std::get<ReferenceInfo>(resource.info);
		return m_resources[refInfo.handle.handle];
	}

	[[nodiscard]] auto actualHandle(ResourceHandle handle) -> ResourceHandle
	{
		auto& res = resource(handle);
		if (auto info = std::get_if<ReferenceInfo>(&res.info))
			return info->handle;
		return handle;
	}

	[[nodiscard]] auto buffer(BufferHandle handle) -> Buffer&
	{
		assert(handle.isValid());
		assert(handle.handle < m_buffers.size());
		return m_buffers[handle.handle];
	}

	[[nodiscard]] auto image(TextureHandle handle) -> Image&
	{
		assert(handle.isValid());
		assert(handle.handle < m_images.size());
		return m_images[handle.handle];
	}

	auto addNode(std::unique_ptr<RenderPass> pass) -> NodeHandle
	{
		auto nodeInfo = pass->info();
		m_nodes.emplace_back(nodeInfo, std::move(pass));
		return NodeHandle{ static_cast<uint32_t>(m_nodes.size() - 1) };
	}

	auto addBuffer(const std::string& name, ResourceUsage usage, const BufferInfo& info) -> ResourceHandle
	{
		m_resources.emplace_back(name, usage, info);
		return ResourceHandle{ static_cast<uint32_t>(m_resources.size() - 1) };
	}

	auto addImage(const std::string& name, ResourceUsage usage, const TextureInfo& info) -> ResourceHandle
	{
		m_resources.emplace_back(name, usage, info);
		return ResourceHandle{ static_cast<uint32_t>(m_resources.size() - 1) };
	}

	auto addReference(const std::string& name, ResourceUsage usage) -> ResourceHandle
	{
		m_resources.emplace_back(name, usage, ReferenceInfo{});
		return ResourceHandle{ static_cast<uint32_t>(m_resources.size() - 1) };
	}

private:
	auto createBuffer(const BufferInfo& info) -> BufferHandle
	{
		m_buffers.emplace_back();
		return BufferHandle{ static_cast<uint32_t>(m_buffers.size() - 1) };
	}

	auto createImage(const TextureInfo& info) -> TextureHandle
	{
		m_images.emplace_back();
		return TextureHandle{ static_cast<uint32_t>(m_images.size() - 1) };
	}

	std::vector<Node> m_nodes;
	std::vector<Resource> m_resources;
	std::vector<Buffer> m_buffers;
	std::vector<Image> m_images;
};
