#pragma once

namespace rendersystem
{
	class RenderSystem;
}

namespace meshsystem
{
	class MeshSystem;
}

namespace debugview
{
	class SetShaderProperties;
}

namespace nvlogo
{

class NvLogo
{
public:
	static NvLogo *create(rendersystem::RenderSystem *renderSystem,meshsystem::MeshSystem *meshSystem);
	virtual void	process(float dtime) = 0;

	virtual void	render(debugview::SetShaderProperties *callback,bool isZup) = 0;

	virtual void 	release(void) = 0;


};

}
