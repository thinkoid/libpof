#include <memory>
#include "geometry/transform.hh"
#include <pugixml.hpp>

#ifndef _DAEDataStructs_H_
#define _DAEDataStructs_H_

class DAEVectorInput
{
public:
    DAEVectorInput() { valid = false; }
    DAEVectorInput(const DAEVectorInput &) = delete;
    DAEVectorInput &operator=(const DAEVectorInput &) = delete;
    DAEVectorInput(DAEVectorInput &&other);
    DAEVectorInput &operator=(DAEVectorInput &&other);

    DAEVectorInput(pugi::xml_node element);
    bool is_valid() const;
    geom::vec3_t< float > operator[](size_t index) const;

private:
    int x, y, z, strides;
    std::vector< float > values;
    bool valid;
};

class DAEUvInput
{
public:
    DAEUvInput() { valid = false; }
    DAEUvInput(const DAEUvInput &) = delete;
    DAEUvInput &operator=(const DAEUvInput &) = delete;
    DAEUvInput(DAEUvInput &&other);
    DAEUvInput &operator=(DAEUvInput &&other);

    DAEUvInput(pugi::xml_node element);
    bool is_valid() const;
    std::pair< float, float > operator[](size_t index) const;

private:
    int u, v, strides;
    std::vector< float > values;
    bool valid;
};

class DAEInputs
{
public:
    DAEInputs(pugi::xml_node &element);
    virtual ~DAEInputs() { }

    geom::vec3_t< float > position(size_t index) const;
    geom::vec3_t< float > normal(size_t index) const;
    std::pair< float, float > uv(size_t index) const;

private:
    int max_offset;
    int pos_offset;
    int norm_offset;
    int uv_offset;
    DAEVectorInput pos;
    DAEVectorInput norm;
    DAEUvInput uvs;
    std::vector< int > refs;
};

// parses ints into a vector
void parse_int_array(const char *chars, std::vector< int > *result,
                     unsigned int count = -1);
// parses floats into a vector
std::vector< float > parse_float_array(const char *chars,
                                       unsigned int count = -1);
std::string write_int_array(const std::vector< int > &vec);
std::string write_float_array(const std::vector< float > &vec);
std::string write_vector3d(geom::vec3_t< float > vec,
                           geom::vec3_t< float > scale = geom::vec3_t< float >{
                               1, 1, 1 });
geom::vec3_t< float > absolute_to_relative(geom::vec3_t< float > vec,
                                           pcs_sobj *subobj,
                                           std::vector< pcs_sobj * > *subobjs);
std::string int_to_string(int i);
void add_accessor(pugi::xml_node element, std::string source, int count,
                  bool uv = false);
void add_param(pugi::xml_node accessor, std::string name);
std::string strip_texture(std::string path);
bool vector3d_comparator(const geom::vec3_t< float > &a,
                         const geom::vec3_t< float > &b);
bool float_pair_comparator(const std::pair< float, float > &a,
                           const std::pair< float, float > &b);
geom::vec3_t< float > radius_to_scale(float radius);
void add_scale(pugi::xml_node element, geom::vec3_t< float > scale,
               geom::vec3_t< float > parent_scale = geom::vec3_t< float >{ 1, 1,
                                                                           1 });
void filter_string(std::string &base, const std::string &property);
void trim_extra_spaces(std::string &s);
std::string get_name(const pugi::xml_node &element);

#endif
