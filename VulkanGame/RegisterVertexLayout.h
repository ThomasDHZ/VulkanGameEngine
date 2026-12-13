#pragma once
#include <VertexLayoutRegistry.h>
#include <Vertex.h>

enum VertexLayoutEnum : uint32
{
    kVertexLayout_NullVertex = 0,
    kVertexLayout_Vertex2D,
    kVertexLayout_SkyBoxVertex,
    kVertexLayout_Line2DVertex,
    kVertexLayout_Line3DVertex,
    kVertexLayout_PointVertex,
    kVertexLayout_TextVertex,
    kVertexLayout_Undefined
};

void RegisterVertexLayouts();
void RegisterVertexUpdateCommand();

