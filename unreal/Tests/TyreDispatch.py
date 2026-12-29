"""Run the stock TYRE_CONTACT body as a compute shader, without the UE material graph."""
import runpy
from pathlib import Path
import subprocess
import sys
import tempfile
from unittest.mock import Mock, patch

import numpy as np
import vulkan as vk


def contact_body(materials):
    with patch.dict(sys.modules, {"unreal": Mock()}):
        return runpy.run_path(str(materials))["TYRE_CONTACT"]


def swap_sector(body, *, legacy):
    """Exchange only the stamped 48-chord basis for isolated comparisons."""
    now = """float2 e0 = normalize(float2(cos(a),-face*sin(a)));
        float2 e1 = .99144486137*e0+.13052619222*face*float2(e0.y,-e0.x);"""
    then = """float2 e0 = float2(cos(a),-face*sin(a));
        float2 e1 = float2(cos(a+pitch),-face*sin(a+pitch));"""
    if not legacy:
        now, then = then, now
    if body.count(now) != 1:
        raise ValueError('expected one stamp sector in TYRE_CONTACT')
    return body.replace(now, then)


def previous_sector(body):
    return swap_sector(body,legacy=True)


def compression_stage(body):
    start = '// Split tread compression.'
    end = '// CPD 30/31'
    if body.count(start)!=1 or body.count(end)!=1 or body.index(end)<body.index(start):
        raise ValueError('expected one compression stage before arch contact')
    return body[body.index(start):body.index(end)]


def shoulder_pair(stack,dxc,before,live):
    """Isolate shoulder movement with a common sector basis and tread seat."""
    prior = swap_sector(contact_body(before),legacy=False)
    body = contact_body(live)
    anchor = '// CPD 30/31'
    if prior.count(anchor)!=1 or '// Split tread compression.' in prior:
        raise ValueError('expected a pre-compression shoulder control')
    prior = prior.replace(anchor,compression_stage(body)+anchor)
    return [dispatch(stack,compile_body(dxc,src),65536) for src in (prior,body)]


def compile_contact(compiler, materials):
    return compile_body(compiler, contact_body(materials))


def compile_body(compiler, body):
    shader = """
RWStructuredBuffer<float4> Data : register(u0);
float3 Contact(float3 LocalCM, float2 TreadUV)
{
    const float Stamped = 1.;
    const float InkCM = 0.;
    float4 a = Data[0], b = Data[1], c = Data[2], d = Data[3], e = Data[4];
    float DropCM = a.x, TearAmount = a.y, TearAngle = a.z, TearSide = a.w;
    float FlangeCM = b.x, BeadShift = b.y, BeadAngle = b.z, BeadArc = b.w;
    float RimDentCM = c.x, RimAngle = c.y, RimArc = c.z;
    float RimDentCM2 = c.w, RimAngle2 = d.x, RimArc2 = d.y;
    float RimDentCM3 = d.z, RimAngle3 = d.w, RimArc3 = e.x;
    float RimDentCM4 = e.y, RimAngle4 = e.z, RimArc4 = e.w;
    float4 plane = Data[5];
    float PatchX = plane.x, PatchY = plane.y, PatchZ = plane.z, PatchHeight = plane.w;
    float PatchWeight = Data[6].x, PatchTrail = Data[6].y;
    float PatchHeel = Data[6].z, PatchRebound = Data[6].w;
    float SecondTearAmount = Data[7].x, SecondTearAngle = Data[7].y;
    float ArchX = Data[7].z, ArchZ = Data[7].w;
    float3 UpAxis = Data[8].xyz;
""" + body + """
}
[numthreads(64,1,1)]
void main(uint3 id : SV_DispatchThreadID)
{
    if (id.x >= (uint)Data[8].w) return;
    float4 vertex = Data[9+id.x];
    float3 delta = Contact(vertex.xyz,float2(vertex.w,-12.));
    Data[9+id.x] = float4(vertex.xyz+delta,1.);
}
"""
    with tempfile.TemporaryDirectory() as tmp:
        source = Path(tmp)/"stock.hlsl"
        target = Path(tmp)/"stock.spv"
        source.write_text(shader,encoding="utf-8")
        subprocess.run([compiler, "-spirv", "-fspv-target-env=vulkan1.0", "-T","cs_6_0",
                        "-HV","2021","-WX","-O3","-E","main", str(source), "-Fo", str(target)], check=True)
        return target.read_bytes()


def dispatch(stack, code, capacity):
    """One coherent device allocation, one pipeline. Wait between test poses."""
    instance = vk.vkCreateInstance(vk.VkInstanceCreateInfo(),None)
    stack.callback(vk.vkDestroyInstance,instance,None)
    physical = vk.vkEnumeratePhysicalDevices(instance)[0]
    print(vk.vkGetPhysicalDeviceProperties(physical).deviceName, len(code), 'bytes SPIR-V', file=sys.stderr)
    family = next(i for i,q in enumerate(vk.vkGetPhysicalDeviceQueueFamilyProperties(physical))
                  if q.queueFlags & vk.VK_QUEUE_COMPUTE_BIT)
    qi = vk.VkDeviceQueueCreateInfo(queueFamilyIndex=family, queueCount=1, pQueuePriorities=[1.])
    device = vk.vkCreateDevice(physical, vk.VkDeviceCreateInfo(pQueueCreateInfos=[qi]),None)
    stack.callback(vk.vkDestroyDevice,device,None)
    queue = vk.vkGetDeviceQueue(device,family,0)

    def create(name, **kwargs):
        info = getattr(vk,"Vk"+name+"CreateInfo")(**kwargs)
        obj = getattr(vk,"vkCreate"+name)(device,info,None)
        stack.callback(getattr(vk,"vkDestroy"+name), device,obj,None)
        return obj

    size = (9+capacity)*16
    buffer = vk.vkCreateBuffer(device,vk.VkBufferCreateInfo(
        size=size, usage=vk.VK_BUFFER_USAGE_STORAGE_BUFFER_BIT,sharingMode=vk.VK_SHARING_MODE_EXCLUSIVE),None)
    req = vk.vkGetBufferMemoryRequirements(device,buffer)
    types = vk.vkGetPhysicalDeviceMemoryProperties(physical)
    required = vk.VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | vk.VK_MEMORY_PROPERTY_HOST_COHERENT_BIT
    index = next(i for i in range(types.memoryTypeCount)
                 if req.memoryTypeBits & (1<<i) and types.memoryTypes[i].propertyFlags & required == required)
    memory = vk.vkAllocateMemory(device,vk.VkMemoryAllocateInfo(
        allocationSize=req.size,memoryTypeIndex=index),None)
    stack.callback(vk.vkFreeMemory,device,memory,None)
    stack.callback(vk.vkDestroyBuffer,device,buffer,None)
    vk.vkBindBufferMemory(device,buffer,memory,0)
    mapped = vk.vkMapMemory(device,memory,0,size,0)
    stack.callback(vk.vkUnmapMemory,device,memory)
    data = np.frombuffer(mapped,dtype='<f4').reshape((-1,4))
    kind, stage = vk.VK_DESCRIPTOR_TYPE_STORAGE_BUFFER, vk.VK_SHADER_STAGE_COMPUTE_BIT
    binding = vk.VkDescriptorSetLayoutBinding(binding=0,descriptorType=kind,descriptorCount=1,stageFlags=stage)
    table = create("DescriptorSetLayout", pBindings=[binding])
    layout = create("PipelineLayout",pSetLayouts=[table])
    pool = create("DescriptorPool",maxSets=1,pPoolSizes=[vk.VkDescriptorPoolSize(type=kind,descriptorCount=1)])
    sets = vk.vkAllocateDescriptorSets(device,vk.VkDescriptorSetAllocateInfo(descriptorPool=pool,pSetLayouts=[table]))
    info = vk.VkDescriptorBufferInfo(buffer=buffer,offset=0,range=size)
    write = vk.VkWriteDescriptorSet(dstSet=sets[0],dstBinding=0,descriptorType=kind,pBufferInfo=[info])
    vk.vkUpdateDescriptorSets(device,1,[write],0,None)
    module = create("ShaderModule",codeSize=len(code),pCode=code)
    shader = vk.VkPipelineShaderStageCreateInfo(stage=stage,module=module,pName="main")
    pi = vk.VkComputePipelineCreateInfo(stage=shader,layout=layout)
    pipeline = vk.vkCreateComputePipelines(device,vk.VK_NULL_HANDLE,1,[pi],None)[0]
    stack.callback(vk.vkDestroyPipeline,device,pipeline,None)
    commands = create("CommandPool",queueFamilyIndex=family)
    cmd = vk.vkAllocateCommandBuffers(device,vk.VkCommandBufferAllocateInfo(
        commandPool=commands,level=vk.VK_COMMAND_BUFFER_LEVEL_PRIMARY,commandBufferCount=1))[0]
    vk.vkBeginCommandBuffer(cmd,vk.VkCommandBufferBeginInfo())
    point = vk.VK_PIPELINE_BIND_POINT_COMPUTE
    vk.vkCmdBindPipeline(cmd,point,pipeline)
    vk.vkCmdBindDescriptorSets(cmd,point,layout,0,1,sets,0,None)
    vk.vkCmdDispatch(cmd,(capacity+63)//64,1,1)
    barrier = vk.VkMemoryBarrier(srcAccessMask=vk.VK_ACCESS_SHADER_WRITE_BIT,dstAccessMask=vk.VK_ACCESS_HOST_READ_BIT)
    vk.vkCmdPipelineBarrier(cmd,vk.VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT,vk.VK_PIPELINE_STAGE_HOST_BIT,
                            0,1,[barrier],0,None,0,None)
    vk.vkEndCommandBuffer(cmd)
    submit = vk.VkSubmitInfo(pCommandBuffers=[cmd])

    def run(vertices, cpd, up):
        count = len(vertices)
        if count > capacity or len(cpd) not in (27,28,30,32):
            raise ValueError("wrong buffer dimensions")
        data[:8].fill(0.)
        data[:8].reshape(-1)[:len(cpd)] = cpd
        data[8] = (*up,count)
        points = data[9:9+count]
        points[:] = vertices[:,[0,1,2,6]]
        vk.vkQueueSubmit(queue,1,[submit],vk.VK_NULL_HANDLE)
        vk.vkQueueWaitIdle(queue)
        if not (points[:,3]==1.).all() or not np.isfinite(points).all():
            raise ValueError("invalid shader output")
        return points[:,:3].astype(float)

    return run
