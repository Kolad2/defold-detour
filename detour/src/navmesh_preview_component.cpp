// Runtime marker for the editor's .navmesh component. Navigation remains in detour's Lua API.
// The editor preview must not add a second debug draw or an additional crowd at runtime.
#include <dmsdk/sdk.h>
#include <dmsdk/resource/resource.h>
#include <dmsdk/gameobject/component.h>
#include <cstring>

namespace {
dmResource::Result CreateResource(const dmResource::ResourceCreateParams* p) {
    if (p->m_BufferSize != 4 || std::memcmp(p->m_Buffer, "NVP1", 4))
        return dmResource::RESULT_FORMAT_ERROR;
    dmResource::SetResource(p->m_Resource, new char(0));
    return dmResource::RESULT_OK;
}
dmResource::Result DestroyResource(const dmResource::ResourceDestroyParams* p) {
    delete static_cast<char*>(dmResource::GetResource(p->m_Resource));
    return dmResource::RESULT_OK;
}
dmResource::Result RecreateResource(const dmResource::ResourceRecreateParams* p) {
    return p->m_BufferSize == 4 && !std::memcmp(p->m_Buffer, "NVP1", 4)
        ? dmResource::RESULT_OK : dmResource::RESULT_FORMAT_ERROR;
}
ResourceResult RegisterResource(HResourceTypeContext context, HResourceType type) {
    return (ResourceResult)dmResource::SetupType(context, type, 0, 0, CreateResource, 0,
                                                DestroyResource, RecreateResource);
}
dmGameObject::CreateResult CreateComponent(const dmGameObject::ComponentCreateParams&) {
    return dmGameObject::CREATE_RESULT_OK;
}
dmGameObject::CreateResult DestroyComponent(const dmGameObject::ComponentDestroyParams&) {
    return dmGameObject::CREATE_RESULT_OK;
}
dmGameObject::Result RegisterComponent(const dmGameObject::ComponentTypeCreateCtx*, dmGameObject::ComponentType* type) {
    dmGameObject::ComponentTypeSetHasUserData(type, false);
    dmGameObject::ComponentTypeSetReadsTransforms(type, false);
    dmGameObject::ComponentTypeSetCreateFn(type, CreateComponent);
    dmGameObject::ComponentTypeSetDestroyFn(type, DestroyComponent);
    return dmGameObject::RESULT_OK;
}
}
DM_DECLARE_RESOURCE_TYPE(NavMeshPreviewResource, "navmeshc", RegisterResource, 0);
DM_DECLARE_COMPONENT_TYPE(NavMeshPreviewComponent, "navmeshc", RegisterComponent, 0);
