#include "parse.h"
 

void draw_OBJmodel(const std::string& file, void(*procedure)(), size_t number_of_verticles)
{
    static Parser p;
    static bool is_parsed = false;

    if(is_parsed == false) {
        try
        {
            std::cout << "Start of parsing\n";
            auto start = std::chrono::high_resolution_clock::now();
            p.parse_file(file, number_of_verticles);
            auto result =  std::chrono::high_resolution_clock::now() - start;
            std::cout << result <<'\n';
            is_parsed = true;
        }
        catch (const std::runtime_error& re)
        {
            std::cout << re.what();
        }
        if (p.get_vertices().empty() || p.get_indices().empty()) {
            std::cerr << "No data to draw" << std::endl;
            return;
        }
    }
    glPushMatrix();
    ///
    if (procedure != nullptr) procedure();

    glEnableClientState(GL_NORMAL_ARRAY);
    glEnableClientState(GL_VERTEX_ARRAY);

    glVertexPointer(3, GL_FLOAT, 0, p.get_vertices().data());
    glNormalPointer(GL_FLOAT, 0,p.get_normals().data());
    glDrawElements(GL_TRIANGLES, p.get_indices().size(), GL_UNSIGNED_INT, p.get_indices().data());

    glDisableClientState(GL_NORMAL_ARRAY);
    glDisableClientState(GL_VERTEX_ARRAY);

    glPopMatrix();
}

/////////////////////////////////////////////////////////////////////////////////////////////

struct VertexKey {
    uint32_t posIdx;
    uint32_t normIdx;

    bool operator==(const VertexKey& other) const {
        return posIdx == other.posIdx && normIdx == other.normIdx;
    }
};

struct KeyHash {
    std::size_t operator()(const VertexKey& k) const {
        return (static_cast<uint64_t>(k.posIdx) << 32) | k.normIdx;
    }
};

void Parser::normalize_normals_simd(std::vector<float>& normals) {

    static const bool has_avx = []() {
#ifdef __AVX__
        return true;
#else
        // Runtime check (для Windows)
        int cpuInfo[4];
        __cpuid(cpuInfo, 1);
        return (cpuInfo[2] & (1 << 28)) != 0;  // AVX bit
#endif
        }();

    if (has_avx) {
        normalize_normals_avx(normals);  
    }
    else {
       
        const size_t float_count = normals.size();
        if (float_count == 0) return;

        const size_t vec4_count = float_count / 12;

#pragma omp parallel for
        for (size_t i = 0; i < vec4_count; ++i) {
            const size_t idx = i * 12;

            __m128 vx = _mm_loadu_ps(&normals[idx]);
            __m128 vy = _mm_loadu_ps(&normals[idx + 4]);
            __m128 vz = _mm_loadu_ps(&normals[idx + 8]);

            __m128 len2 = _mm_add_ps(_mm_add_ps(
                _mm_mul_ps(vx, vx),
                _mm_mul_ps(vy, vy)),
                _mm_mul_ps(vz, vz));

            __m128 epsilon = _mm_set1_ps(1e-8f);
            len2 = _mm_max_ps(len2, epsilon);
            __m128 len = _mm_sqrt_ps(len2);

            vx = _mm_div_ps(vx, len);
            vy = _mm_div_ps(vy, len);
            vz = _mm_div_ps(vz, len);

            _mm_storeu_ps(&normals[idx], vx);
            _mm_storeu_ps(&normals[idx + 4], vy);
            _mm_storeu_ps(&normals[idx + 8], vz);
        }

      
        const size_t remainder_start = vec4_count * 12;
        for (size_t i = remainder_start; i + 2 < float_count; i += 3) {
            float x = normals[i];
            float y = normals[i + 1];
            float z = normals[i + 2];
            float len = sqrtf(x * x + y * y + z * z);
            if (len > 1e-8f) {
                normals[i] = x / len;
                normals[i + 1] = y / len;
                normals[i + 2] = z / len;
            }
        }
    }
}

void Parser::normalize_normals_avx(std::vector<float>& normals) {
    const size_t float_count = normals.size();
    if (float_count == 0) return;

  
    const size_t vec8_count = float_count / 24;

    if (vec8_count > 0) {
#pragma omp parallel for
        for (size_t i = 0; i < vec8_count; ++i) {
            const size_t idx = i * 24;

            
            __m256 vx = _mm256_loadu_ps(&normals[idx]);      
            __m256 vy = _mm256_loadu_ps(&normals[idx + 8]);   
            __m256 vz = _mm256_loadu_ps(&normals[idx + 16]);  

           
            __m256 x2 = _mm256_mul_ps(vx, vx);
            __m256 y2 = _mm256_mul_ps(vy, vy);
            __m256 z2 = _mm256_mul_ps(vz, vz);

            __m256 len2 = _mm256_add_ps(x2, y2);
            len2 = _mm256_add_ps(len2, z2);

            
            __m256 epsilon = _mm256_set1_ps(1e-8f);
            len2 = _mm256_max_ps(len2, epsilon);

           
            __m256 len = _mm256_sqrt_ps(len2);

            
            vx = _mm256_div_ps(vx, len);
            vy = _mm256_div_ps(vy, len);
            vz = _mm256_div_ps(vz, len);

            
            _mm256_storeu_ps(&normals[idx], vx);
            _mm256_storeu_ps(&normals[idx + 8], vy);
            _mm256_storeu_ps(&normals[idx + 16], vz);
        }
    }

 
    const size_t remainder_start = vec8_count * 24;
    for (size_t i = remainder_start; i + 2 < float_count; i += 3) {
        float x = normals[i];
        float y = normals[i + 1];
        float z = normals[i + 2];
        float len = sqrtf(x * x + y * y + z * z);
        if (len > 1e-8f) {
            normals[i] = x / len;
            normals[i + 1] = y / len;
            normals[i + 2] = z / len;
        }
    }
}
/////////


void Parser::parse_file(const std::string& file_name, size_t number_of_verticles) {
    
    //
    std::ifstream ifs(file_name, std::ios::binary | std::ios::ate);
    if (!ifs.is_open()) {
        throw std::runtime_error("Cannot open file: " + file_name);
    }

   
    const auto file_size = ifs.tellg();
    ifs.seekg(0, std::ios::beg);


    std::string content;
    content.reserve(file_size);

 
    content.assign(std::istreambuf_iterator<char>(ifs),
        std::istreambuf_iterator<char>());
    ifs.close();

    
    const size_t estimated_vertices = number_of_verticles;
    const size_t estimated_faces = estimated_vertices * 2;

    std::vector<float> tempPositions;
    std::vector<float> tempNormals;
    tempPositions.reserve(estimated_vertices * 3 + 10000);
    tempNormals.reserve(estimated_vertices * 3);

     
    std::pmr::unsynchronized_pool_resource pool;
    std::pmr::unordered_map<VertexKey, unsigned int, KeyHash> vertexMap(&pool);
    vertexMap.reserve(estimated_vertices);
    vertexMap.max_load_factor(0.7);

    std::vector<Vertex> tempVertices;
    std::vector<unsigned int> tempIndices;
    std::vector<float> tempNormalsOut;

    tempVertices.reserve(estimated_vertices);
    tempIndices.reserve(estimated_faces * 3);
    tempNormalsOut.reserve(estimated_faces * 3);

    
    const char* data = content.data();
    const char* end = data + content.size();

    while (data < end) {
        
        while (data < end && (*data == ' ' || *data == '\t' || *data == '\r')) {
            data++;
        }

        if (data >= end) break;

        
        if (*data == '#') {
            while (data < end && *data != '\n') data++;
            data++;
            continue;
        }

        
        switch (*data) {
        case 'v': {
            data++;
            if (data >= end) break;

            if (*data == 'n') {  // vn
                data++;
                float nx = parse_number<float>(data);
                float ny = parse_number<float>(data);
                float nz = parse_number<float>(data);
                tempNormals.push_back(nx);
                tempNormals.push_back(ny);
                tempNormals.push_back(nz);
            }
            else if (*data == ' ' || *data == '\t') {  // v
                float x = parse_number<float>(data);
                float y = parse_number<float>(data);
                float z = parse_number<float>(data);
                tempPositions.push_back(x);
                tempPositions.push_back(y);
                tempPositions.push_back(z);
            }

            
            while (data < end && *data != '\n') data++;
            data++;
            break;
        }

        case 'f': {
            data++;
            
            std::array<VertexKey, 4> faceKeys;  
            size_t vertexCount = 0;

            while (data < end && *data != '\n' && vertexCount < 4) {
               
                while (data < end && (*data == ' ' || *data == '\t')) data++;
                if (data >= end || *data == '\n') break;

                VertexKey key{ 0, 0 };

              
                key.posIdx = parse_number<int>(data) - 1;

                if (data < end && *data == '/') {
                    data++;
                    
                    if (data < end && *data >= '0' && *data <= '9') {
                        parse_number<int>(data);
                    }

                    if (data < end && *data == '/') {
                        data++;
                        
                        key.normIdx = parse_number<int>(data) - 1;
                    }
                }

                faceKeys[vertexCount++] = key;
            }

            // Триангуляция
            if (vertexCount >= 3) {
                for (size_t i = 1; i < vertexCount - 1; ++i) {
                    const auto& k0 = faceKeys[0];
                    const auto& k1 = faceKeys[i];
                    const auto& k2 = faceKeys[i + 1];

                    // Обработка треугольника
                    for (const auto& key : { k0, k1, k2 }) {
                        auto it = vertexMap.find(key);

                        if (it == vertexMap.end()) {
                            // Добавляем новую вершину
                            const size_t posIdx = key.posIdx * 3;
                            const size_t normIdx = key.normIdx * 3;

                            Vertex v{ 0, 0, 0 };
                            if (posIdx + 2 < tempPositions.size()) {
                                v.x = tempPositions[posIdx];
                                v.y = tempPositions[posIdx + 1];
                                v.z = tempPositions[posIdx + 2];
                            }

                            unsigned int newIdx = tempVertices.size();
                            tempVertices.push_back(v);
                            vertexMap[key] = newIdx;
                            tempIndices.push_back(newIdx);

                            if (normIdx + 2 < tempNormals.size()) {
                                tempNormalsOut.push_back(tempNormals[normIdx]);
                                tempNormalsOut.push_back(tempNormals[normIdx + 1]);
                                tempNormalsOut.push_back(tempNormals[normIdx + 2]);
                            }
                            else {
                                tempNormalsOut.push_back(0);
                                tempNormalsOut.push_back(0);
                                tempNormalsOut.push_back(0);
                            }
                        }
                        else {
                            tempIndices.push_back(it->second);
                        }
                    }
                }
            }

            // Переходим к следующей строке
            while (data < end && *data != '\n') data++;
            data++;
            break;
        }

        default:
            
            while (data < end && *data != '\n') data++;
            data++;
            break;
        }
    }

    
    vertices = std::move(tempVertices);
    indices  = std::move(tempIndices);
    normals  = std::move(tempNormalsOut);

    if (!normals.empty()) {
        auto start = std::chrono::high_resolution_clock::now();  // Для замера
        normalize_normals_simd(normals);
        auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(
            std::chrono::high_resolution_clock::now() - start);
        std::cout << "Normalization (SIMD): " << duration.count() << " ms\n";
    }

    std::cout << "Loaded: " << vertices.size() << " vertices, "
        << indices.size() / 3 << " triangles\n";
}




/////////////////////////////////////////////////////////////////////////////////////////////
inline const std::vector<Vertex>& Parser::get_vertices() const noexcept
{
    return vertices;
}
inline const std::vector<unsigned int>& Parser::get_indices() const noexcept
{
    return indices;
}
inline const std::vector<float>& Parser::get_normals() const noexcept
{
    return normals;
}
void Parser::clear_all()
{
    vertices.clear();
    vertices.shrink_to_fit();
    indices.clear();
    indices.shrink_to_fit();
    normals.clear();
    normals.shrink_to_fit();
}
