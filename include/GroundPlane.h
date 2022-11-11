#pragma once

namespace rendersystem
{
	class RenderSystem;
}

namespace debugview
{
	class SetShaderProperties;
}

namespace groundplane
{

class GroundPlane
{
public:
	static GroundPlane *create(rendersystem::RenderSystem *renderSystem);

	virtual void	render(debugview::SetShaderProperties *callback,bool isZup) = 0;

	virtual void 	release(void) = 0;


};

}
