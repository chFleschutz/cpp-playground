#pragma once

#include "node.h"

class RenderPass
{
public:
	virtual ~RenderPass() = default;

	virtual auto info() -> Node::Info = 0;
	virtual void execute() = 0;
};
