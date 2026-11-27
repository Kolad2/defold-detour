package com.dynamo.bob.pipeline;

import com.dynamo.bob.Builder;
import com.dynamo.bob.BuilderParams;
import com.dynamo.bob.Task;
import com.dynamo.bob.CompileExceptionError;
import com.dynamo.bob.fs.IResource;
import com.fasterxml.jackson.databind.JsonNode;
import com.fasterxml.jackson.databind.ObjectMapper;
import java.io.IOException;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;

/** The component is an editor preview. Its runtime marker has no update/render callbacks. */
@BuilderParams(name="NavMesh", inExts={".navmesh"}, outExt=".navmeshc")
public class NavMeshBuilder extends Builder {
    @Override public Task create(IResource input) throws IOException, CompileExceptionError {
        JsonNode config;
        try { config = new ObjectMapper().readTree(input.getContent()); }
        catch (Exception e) { throw new CompileExceptionError(input, 0, "Invalid NavMesh JSON: " + e.getMessage()); }
        String path = config.path("source").asText("");
        if (!path.startsWith("/") || !path.endsWith(".bin"))
            throw new CompileExceptionError(input, 0, "NavMesh source must be a project /path/file.bin");
        IResource source = project.getResource(path);
        if (!source.exists()) throw new CompileExceptionError(input, 0, "NavMesh source not found: " + path);
        return Task.newBuilder(this).setName(params.name()).addInput(input).addInput(source)
            .addOutput(input.changeExt(params.outExt())).build();
    }
    @Override public void build(Task task) throws IOException, CompileExceptionError {
        byte[] data = task.input(1).getContent();
        ByteBuffer b = ByteBuffer.wrap(data).order(ByteOrder.LITTLE_ENDIAN);
        if (data.length < 40 || b.getInt() != 0x4d534554 || b.getInt() != 1)
            throw new CompileExceptionError(task.input(0), 0, "Expected RecastDemo MSET v1 NavMesh");
        task.output(0).setContent(new byte[]{'N', 'V', 'P', '1'});
    }
}
