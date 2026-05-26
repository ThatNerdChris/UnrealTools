#include <Alembic/AbcCoreOgawa/All.h>
#include <Alembic/AbcGeom/All.h>

#include <cstdint>
#include <exception>
#include <iostream>
#include <string>
#include <vector>

int main(int argc, char** argv)
{
    if (argc != 2)
    {
        std::cerr << "Usage: GenerateAlembicFixture <output.abc>\n";
        return 2;
    }

    try
    {
        const std::string outputPath = argv[1];
        Alembic::Abc::OArchive archive(Alembic::AbcCoreOgawa::WriteArchive(), outputPath);
        Alembic::AbcGeom::OPolyMesh mesh(archive.getTop(), "CodexTriangle");
        Alembic::AbcGeom::OPolyMeshSchema& schema = mesh.getSchema();

        const std::vector<Imath::V3f> positions = {
            Imath::V3f(0.0f, 0.0f, 0.0f),
            Imath::V3f(100.0f, 0.0f, 0.0f),
            Imath::V3f(0.0f, 100.0f, 0.0f),
        };
        const std::vector<std::int32_t> faceIndices = {0, 1, 2};
        const std::vector<std::int32_t> faceCounts = {3};
        const std::vector<Imath::V2f> uvs = {
            Imath::V2f(0.0f, 0.0f),
            Imath::V2f(1.0f, 0.0f),
            Imath::V2f(0.0f, 1.0f),
        };
        const std::vector<Imath::V3f> normals = {
            Imath::V3f(0.0f, 0.0f, 1.0f),
            Imath::V3f(0.0f, 0.0f, 1.0f),
            Imath::V3f(0.0f, 0.0f, 1.0f),
        };

        Alembic::AbcGeom::OPolyMeshSchema::Sample sample(
            Alembic::AbcGeom::P3fArraySample(positions.data(), positions.size()),
            Alembic::Abc::Int32ArraySample(faceIndices.data(), faceIndices.size()),
            Alembic::Abc::Int32ArraySample(faceCounts.data(), faceCounts.size()));

        Alembic::AbcGeom::OV2fGeomParam::Sample uvSample(
            Alembic::AbcGeom::V2fArraySample(uvs.data(), uvs.size()),
            Alembic::AbcGeom::kFacevaryingScope);
        sample.setUVs(uvSample);

        Alembic::AbcGeom::ON3fGeomParam::Sample normalSample(
            Alembic::AbcGeom::N3fArraySample(normals.data(), normals.size()),
            Alembic::AbcGeom::kFacevaryingScope);
        sample.setNormals(normalSample);

        schema.set(sample);
        return 0;
    }
    catch (const std::exception& ex)
    {
        std::cerr << "Alembic fixture generation failed: " << ex.what() << "\n";
        return 1;
    }
}
