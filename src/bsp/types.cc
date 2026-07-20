// -*- mode: c++; -*-
#include <bsp/types.hh>

#include <cstring>

namespace pof::bsp {

int
block_header_t::Read(char *buffer) // Binary mode!
{
    memcpy(&id, buffer, sizeof(int));
    buffer += sizeof(int);

    memcpy(&size, buffer, sizeof(int));
    buffer += sizeof(int);

    return MySize();
}


int
defpoints_t::Read(char *buffer, block_header_t hdr)
{
    char *temp = buffer;

    head = hdr;
    memcpy(&n_verts, buffer, sizeof(int));
    buffer += sizeof(int);

    memcpy(&n_norms, buffer, sizeof(int));
    buffer += sizeof(int);

    memcpy(&offset, buffer, sizeof(int));
    buffer += sizeof(int);

    norm_counts.resize(n_verts);
    memcpy(&norm_counts.front(), buffer, n_verts);
    buffer += n_verts;

    // ok this is based off my GUESS .. i hope i guessed correctly
    vertex_data.resize(n_verts);

    //realign the buffer
    buffer = temp;
    buffer += (offset - 8);
    // buffer now in alignment to read the vertex data;

    for (int i = 0; i < n_verts; i++) {
        memcpy(&vertex_data[i].vertex, buffer, sizeof(geom::vec3_t< float >));
        buffer += sizeof(geom::vec3_t< float >);

        if (int(norm_counts[i]) > 0) {
            vertex_data[i].norms.resize(norm_counts[i]);
            memcpy(&vertex_data[i].norms.front(), buffer,
                   sizeof(geom::vec3_t< float >) * int(norm_counts[i]));
            size_t normal_offset = normals.size();
            normals.resize(normals.size() + norm_counts[i]);
            memcpy(&normals.front() + normal_offset, buffer,
                   sizeof(geom::vec3_t< float >) * int(norm_counts[i]));
            buffer += (sizeof(geom::vec3_t< float >) * norm_counts[i]);
        }
        else
            vertex_data[i].norms.clear();
    }
    //vertex_data

    return MySize();
}

int
defpoints_t::MySize()
{
    /*
	struct defpoints_t // 1 - Defines Verticies
	{
		block_header_t head;			//8			|8
		int n_verts;					//4			|12
		int n_norms;					//4			|16
		int offset;						//4			|20			|from start of chunk to vertex data
		unsigned char *norm_counts;		//n_norms	|20+n_norms	|n_verts in size;
		vertex_data_t *vertex_data;			//Equation	|20+n_norms+Equation

	};*/
    int Collector = 0;

    for (int i = 0; i < n_verts; i++) {
        Collector += (int)((unsigned char)norm_counts[i]);
    }

    return (20 + n_verts +
            (sizeof(geom::vec3_t< float >) * (Collector + n_verts)));
}


int
flat_vertex_t::Read(char *buffer)
{
    memcpy(&vertnum, buffer, sizeof(short));
    buffer += sizeof(short);

    memcpy(&normnum, buffer, sizeof(short));
    buffer += sizeof(short);

    return MySize();
}


int
flat_poly_t::Read(char *buffer, block_header_t hdr)
{
    head = hdr;

    memcpy(&normal, buffer, sizeof(geom::vec3_t< float >));
    buffer += sizeof(geom::vec3_t< float >);

    memcpy(&center, buffer, sizeof(geom::vec3_t< float >));
    buffer += sizeof(geom::vec3_t< float >);

    memcpy(&radius, buffer, sizeof(float));
    buffer += sizeof(float);

    memcpy(&nverts, buffer, sizeof(int));
    buffer += sizeof(int);

    memcpy(&red, buffer, sizeof(byte));
    buffer += sizeof(byte);

    memcpy(&green, buffer, sizeof(byte));
    buffer += sizeof(byte);

    memcpy(&blue, buffer, sizeof(byte));
    buffer += sizeof(byte);

    memcpy(&pad, buffer, sizeof(byte));
    buffer += sizeof(byte);

    verts.resize(nverts);

    for (int i = 0; i < nverts; i++) {
        verts[i].Read(buffer);
        buffer += 4; // sizeof short*2 - which is the size of a flat_vertex_t
    }

    return MySize();
}


int
tmap_vertex_t::Read(char *buffer)
{
    memcpy(&vertnum, buffer, sizeof(short));
    buffer += sizeof(short);

    memcpy(&normnum, buffer, sizeof(short));
    buffer += sizeof(short);

    memcpy(&u, buffer, sizeof(float));
    buffer += sizeof(float);

    memcpy(&v, buffer, sizeof(float));
    buffer += sizeof(float);

    return MySize();
}


int
tmap_poly_t::Read(char *buffer, block_header_t hdr)
{
    head = hdr;

    memcpy(&normal, buffer, sizeof(geom::vec3_t< float >));
    buffer += sizeof(geom::vec3_t< float >);

    memcpy(&center, buffer, sizeof(geom::vec3_t< float >));
    buffer += sizeof(geom::vec3_t< float >);

    memcpy(&radius, buffer, sizeof(float));
    buffer += sizeof(float);

    memcpy(&nverts, buffer, sizeof(int));
    buffer += sizeof(int);

    memcpy(&tmap_num, buffer, sizeof(int));
    buffer += sizeof(int);

    verts.resize(nverts);

    for (int i = 0; i < nverts; i++) {
        verts[i].Read(buffer);
        buffer += 12; //12 = sizeof(tmap_vertex_t)
    }

    return MySize();
}


int
sort_norm_t::Read(char *buffer, block_header_t hdr)
{
    head = hdr;

    memcpy(&plane_normal, buffer, sizeof(geom::vec3_t< float >));
    buffer += sizeof(geom::vec3_t< float >);

    memcpy(&plane_point, buffer, sizeof(geom::vec3_t< float >));
    buffer += sizeof(geom::vec3_t< float >);

    memcpy(&reserved, buffer, sizeof(int));
    buffer += sizeof(int);

    memcpy(&front_offset, buffer, sizeof(int));
    buffer += sizeof(int);

    memcpy(&back_offset, buffer, sizeof(int));
    buffer += sizeof(int);

    memcpy(&prelist_offset, buffer, sizeof(int));
    buffer += sizeof(int);

    memcpy(&postlist_offset, buffer, sizeof(int));
    buffer += sizeof(int);

    memcpy(&online_offset, buffer, sizeof(int));
    buffer += sizeof(int);

    memcpy(&min_bounding_box_point, buffer, sizeof(geom::vec3_t< float >));
    buffer += sizeof(geom::vec3_t< float >);

    memcpy(&max_bounding_box_point, buffer, sizeof(geom::vec3_t< float >));
    buffer += sizeof(geom::vec3_t< float >);

    return MySize();
}

} // namespace pof::bsp
