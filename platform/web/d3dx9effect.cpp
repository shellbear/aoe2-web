// D3DX's effects for the browser: ID3DXEffect and D3DXCreateEffectFromFileA,
// for the compiled effects the game ships (resources/_common/shaders/*.fxo,
// fx_2_0; no source ships, and the browser compiles none).
//
// An effect file holds parameters (with their default values; a sampler's
// value is its sampler states), techniques of passes, and in each pass the
// device states the pass sets: render states, the vertex and pixel shaders
// (their bytecode), states taken from a parameter or computed from them by a
// small expression (FXLC). The file is read here as D3DX reads it (the
// layout Wine's d3dx9 documents), and a pass is run as D3DX runs it: its
// states set on the device in their order, then, for each sampler of its
// shaders' constant tables, the sampler parameter's states on that sampler's
// register. The device (d3d9.cpp) draws with what is set; it knows a shader
// by its bytecode, whose translation to GLSL is in webgl.js.

#include "d3d9web.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#include <strings.h>

#include <initializer_list>
#include <memory>
#include <utility>

#define D3DXFX_DONOTSAVESTATE (1 << 0)

// The types past D3DXPT_TEXTURE (d3dx9effect.h), which d3dx9.h does not
// declare as the game does not use them.
enum {
    FxSampler = 10,         // D3DXPT_SAMPLER, then 1D, 2D, 3D and CUBE
    FxSamplerCube = 14,
    FxPixelShader = 15,
    FxVertexShader = 16
};

// The states an effect sets, by their number in the file (D3DX's table of
// states: 103 render states, the texture stage states, ..., the sampler
// states): the ones the browser's device acts on.
static const struct {
    DWORD operation;
    D3DRENDERSTATETYPE state;
} s_renderStates[] = {
    {0, D3DRS_ZENABLE},          {1, D3DRS_FILLMODE},      {3, D3DRS_ZWRITEENABLE},
    {4, D3DRS_ALPHATESTENABLE},  {6, D3DRS_SRCBLEND},      {7, D3DRS_DESTBLEND},
    {8, D3DRS_CULLMODE},         {9, D3DRS_ZFUNC},         {10, D3DRS_ALPHAREF},
    {11, D3DRS_ALPHAFUNC},       {13, D3DRS_ALPHABLENDENABLE}, {73, D3DRS_COLORWRITEENABLE},
    {75, D3DRS_BLENDOP},         {99, D3DRS_SEPARATEALPHABLENDENABLE}, {100, D3DRS_SRCBLENDALPHA},
    {101, D3DRS_DESTBLENDALPHA}, {102, D3DRS_BLENDOPALPHA},
};
static const DWORD kRenderStates = 103;         // operations 0 to 102
static const DWORD kVertexShader = 146;
static const DWORD kPixelShader = 147;
static const DWORD kTexture = 164;
static const DWORD kFirstSamplerState = 165;    // AddressU (D3DSAMP_ADDRESSU) to DMAPOffset
static const DWORD kLastSamplerState = 177;

// The type of a value: of a parameter, an annotation or a state.
struct FxType {
    DWORD type;             // D3DXPARAMETER_TYPE
    DWORD klass;            // D3DXPARAMETER_CLASS
    std::string name;
    std::string semantic;
    DWORD elements;         // 0 for no array
    DWORD rows;
    DWORD columns;
    std::vector<FxType> members;

    bool Numeric() const { return klass != D3DXPC_OBJECT && klass != D3DXPC_STRUCT; }
    bool Sampler() const { return type >= FxSampler && type <= FxSamplerCube; }
    bool Shader() const { return type == FxPixelShader || type == FxVertexShader; }
    bool Texture() const { return type >= D3DXPT_TEXTURE && type < FxSampler; }
    // The number of values of a numeric type, all elements together.
    UINT Count() const { return (elements != 0 ? elements : 1) * rows * columns; }
};

// A state a pass or a sampler sets: its value is in the file, or that of a
// parameter, or computed from parameters by an expression.
struct FxState {
    DWORD operation;        // its number in D3DX's table of states
    DWORD index;            // the light, texture stage or sampler it is for
    FxType type;
    DWORD value;            // a number as its type says, or an object's number
    int parameter;          // the parameter it takes its value from, -1 for none
    std::vector<unsigned char> expression;  // the expression computing it (a "tx" token stream)
    WebShader *shader;      // a shader state's shader
};

struct FxParameter {
    FxType type;
    DWORD flags;
    UINT annotations;
    std::vector<DWORD> value;               // the numbers, as the type says (BOOL, INT, FLOAT bits)
    WebRef<IDirect3DBaseTexture9> texture;  // a texture's
    std::vector<FxState> states;            // a sampler's
};

struct FxPass {
    std::string name;
    UINT annotations;
    std::vector<FxState> states;
};

struct FxTechnique {
    std::string name;
    UINT annotations;
    std::vector<FxPass> passes;
};

// --- numbers of the types --------------------------------------------------------------------

static float AsFloat(DWORD value, DWORD type)
{
    float number;
    switch (type) {
    case D3DXPT_FLOAT:
        memcpy(&number, &value, 4);
        return number;
    case D3DXPT_INT:
        return (float)(INT)value;
    default:
        return value != 0 ? 1.0f : 0.0f;
    }
}

static DWORD FromFloat(float number, DWORD type)
{
    DWORD value;
    switch (type) {
    case D3DXPT_FLOAT:
        memcpy(&value, &number, 4);
        return value;
    case D3DXPT_INT:
        return (DWORD)(INT)number;
    default:
        return number != 0.0f ? TRUE : FALSE;
    }
}

// --- the file -------------------------------------------------------------------------------

// Reads the file's numbers: everything is in 32-bit words, at offsets from
// the start of its data (byte 8). A read past the end fails the effect.
class FxReader {
public:
    FxReader(const unsigned char *data, size_t size) : m_data(data), m_size(size), m_ok(true) {}

    DWORD At(size_t offset)
    {
        if (offset + 4 > m_size) {
            m_ok = false;
            return 0;
        }
        DWORD value;
        memcpy(&value, m_data + offset, 4);
        return value;
    }
    // A name: its length, then its characters (with their 0).
    std::string Name(size_t offset)
    {
        DWORD length = At(offset);
        if (!m_ok || offset + 4 + length > m_size)
            return m_ok = false, std::string();
        std::string name((const char *)m_data + offset + 4, length);
        name.resize(strlen(name.c_str()));
        return name;
    }
    // A block: its size, then its bytes padded to a word. Moves past it.
    std::vector<unsigned char> Block(size_t &offset)
    {
        DWORD length = At(offset);
        if (!m_ok || offset + 4 + length > m_size)
            return m_ok = false, std::vector<unsigned char>();
        std::vector<unsigned char> block(m_data + offset + 4, m_data + offset + 4 + length);
        offset += 4 + ((length + 3) & ~3u);
        return block;
    }
    bool ok() const { return m_ok; }

private:
    const unsigned char *m_data;
    size_t m_size;
    bool m_ok;
};

class WebEffect : public WebUnknown<ID3DXEffect> {
public:
    explicit WebEffect(IDirect3DDevice9 *device) : m_device(device), m_technique(NULL), m_pass(NULL), m_saved(false) {}

    bool Load(const unsigned char *file, size_t size);
    // The effect of that file name built in, for a missing file (the demo's
    // data has no .fxo); false for a name not built in.
    bool LoadBuiltIn(const char *name);

    HRESULT WINAPI GetDesc(D3DXEFFECT_DESC *description) override;
    HRESULT WINAPI GetParameterDesc(D3DXHANDLE parameter, D3DXPARAMETER_DESC *description) override;
    D3DXHANDLE WINAPI GetParameter(D3DXHANDLE parent, UINT index) override;
    D3DXHANDLE WINAPI GetParameterByName(D3DXHANDLE parent, LPCSTR name) override;
    D3DXHANDLE WINAPI GetTechniqueByName(LPCSTR name) override;
    HRESULT WINAPI SetBool(D3DXHANDLE parameter, BOOL value) override;
    HRESULT WINAPI SetInt(D3DXHANDLE parameter, INT value) override;
    HRESULT WINAPI SetFloat(D3DXHANDLE parameter, FLOAT value) override;
    HRESULT WINAPI SetFloatArray(D3DXHANDLE parameter, const float *values, UINT count) override;
    HRESULT WINAPI SetVector(D3DXHANDLE parameter, const D3DXVECTOR4 *vector) override;
    HRESULT WINAPI SetMatrix(D3DXHANDLE parameter, const D3DXMATRIX *matrix) override;
    HRESULT WINAPI SetTexture(D3DXHANDLE parameter, LPDIRECT3DBASETEXTURE9 texture) override;
    HRESULT WINAPI SetTechnique(D3DXHANDLE technique) override;
    HRESULT WINAPI Begin(UINT *passes, DWORD flags) override;
    HRESULT WINAPI BeginPass(UINT pass) override;
    // The parameters are read when a pass begins, and again here: a change
    // made inside a pass (the terrain's textures) reaches the device.
    HRESULT WINAPI CommitChanges() override;
    HRESULT WINAPI EndPass() override
    {
        m_pass = NULL;
        return D3D_OK;
    }
    HRESULT WINAPI End() override;
    // The effect keeps nothing of the device's that a reset loses.
    HRESULT WINAPI OnLostDevice() override { return D3D_OK; }
    HRESULT WINAPI OnResetDevice() override { return D3D_OK; }

private:
    bool ReadType(FxReader &file, size_t &offset, FxType &type);
    bool ReadState(FxReader &file, size_t &offset, FxState &state);
    bool ReadValue(FxReader &file, size_t offset, FxParameter &parameter);
    bool ReadResource(FxReader &file, size_t &offset);
    FxParameter *Parameter(D3DXHANDLE handle);
    int ParameterIndex(const char *name) const;
    DWORD Evaluate(const FxState &state);
    float RunExpression(const std::vector<unsigned char> &expression);
    void Apply(const FxState &state);
    void ApplySamplers(const WebShader *shader);
    void ApplyParameters(const FxPass &pass);
    // The pieces of a built-in effect, in the file's order.
    void AddNumber(const char *name, DWORD type, DWORD klass, DWORD rows, DWORD columns,
                   std::initializer_list<float> values);
    void AddTexture(const char *name);
    void AddSampler(const char *name, const char *texture, std::initializer_list<std::pair<DWORD, DWORD>> states);
    void AddTechnique(const char *name);
    void AddState(DWORD operation, DWORD value);
    void AddStateFrom(DWORD operation, const char *parameter);
    void AddShader(bool pixel, DWORD hash, std::initializer_list<WebShader::Sampler> samplers);

    WebRef<IDirect3DDevice9> m_device;
    std::vector<FxParameter> m_parameters;
    std::vector<FxTechnique> m_techniques;
    std::vector<std::unique_ptr<WebShader>> m_shaders;
    FxTechnique *m_technique;
    const FxPass *m_pass;       // the pass begun, null outside one
    WebDeviceState m_state;     // the device's, saved by Begin
    bool m_saved;
};

// A typedef: type, class, name, semantic, elements, then the rows and
// columns of a number (a vector's columns first), or a structure's members,
// each a typedef following.
bool WebEffect::ReadType(FxReader &file, size_t &offset, FxType &type)
{
    type.type = file.At(offset);
    type.klass = file.At(offset + 4);
    type.name = file.Name(file.At(offset + 8));
    DWORD semantic = file.At(offset + 12);
    type.semantic = semantic != 0 ? file.Name(semantic) : std::string();
    type.elements = file.At(offset + 16);
    type.rows = type.columns = 0;
    offset += 20;
    switch (type.klass) {
    case D3DXPC_VECTOR:
        type.columns = file.At(offset);
        type.rows = file.At(offset + 4);
        offset += 8;
        break;
    case D3DXPC_SCALAR:
    case D3DXPC_MATRIX_ROWS:
    case D3DXPC_MATRIX_COLUMNS:
        type.rows = file.At(offset);
        type.columns = file.At(offset + 4);
        offset += 8;
        break;
    case D3DXPC_STRUCT: {
        DWORD members = file.At(offset);
        offset += 4;
        for (DWORD i = 0; i < members && file.ok(); i++) {
            type.members.push_back(FxType());
            ReadType(file, offset, type.members.back());
        }
        break;
    }
    }
    return file.ok();
}

// A state: its number, its index, the offsets of its typedef and value.
bool WebEffect::ReadState(FxReader &file, size_t &offset, FxState &state)
{
    state.operation = file.At(offset);
    state.index = file.At(offset + 4);
    size_t typeOffset = file.At(offset + 8);
    state.value = file.At(file.At(offset + 12));
    state.parameter = -1;
    state.shader = NULL;
    offset += 16;
    return ReadType(file, typeOffset, state.type) && file.ok();
}

// A parameter's value: its numbers, a texture's or shader's object number,
// or a sampler's states (a count, then the states).
bool WebEffect::ReadValue(FxReader &file, size_t offset, FxParameter &parameter)
{
    const FxType &type = parameter.type;
    if (type.Numeric()) {
        for (UINT i = 0; i < type.Count(); i++)
            parameter.value.push_back(file.At(offset + 4 * i));
    }
    else if (type.Sampler()) {
        if (type.elements != 0) {
            Deferred("arrays of samplers in an effect");
            return true;
        }
        DWORD count = file.At(offset);
        size_t at = offset + 4;
        for (DWORD i = 0; i < count && file.ok(); i++) {
            parameter.states.push_back(FxState());
            ReadState(file, at, parameter.states.back());
        }
    }
    return file.ok();
}

// A resource: what a state's value is, when the file does not give it
// itself. Usage 0: a shader's bytecode for a shader state, an expression for
// another; usage 1: the name of the parameter the value is taken from.
bool WebEffect::ReadResource(FxReader &file, size_t &offset)
{
    DWORD technique = file.At(offset);
    DWORD index = file.At(offset + 4);
    DWORD stateIndex = file.At(offset + 12);
    DWORD usage = file.At(offset + 16);
    offset += 20;
    std::vector<unsigned char> data = file.Block(offset);
    if (!file.ok())
        return false;
    FxState *state = NULL;
    if (technique == 0xffffffff) {
        if (index < m_parameters.size() && stateIndex < m_parameters[index].states.size())
            state = &m_parameters[index].states[stateIndex];
    }
    else if (technique < m_techniques.size() && index < m_techniques[technique].passes.size()
             && stateIndex < m_techniques[technique].passes[index].states.size())
        state = &m_techniques[technique].passes[index].states[stateIndex];
    if (state == NULL)
        return false;
    switch (usage) {
    case 0:
        if (state->type.Shader()) {
            if (data.size() >= 8) {
                m_shaders.push_back(std::unique_ptr<WebShader>(
                    new WebShader((const DWORD *)data.data(), (UINT)data.size())));
                state->shader = m_shaders.back().get();
            }
        }
        else
            state->expression = data;
        break;
    case 1:
        data.push_back(0);
        state->parameter = ParameterIndex((const char *)data.data());
        break;
    default:
        Deferred("effect states chosen from an array (array selectors)");
        break;
    }
    return true;
}

// The structure, at the offset the file's second word gives: the counts of
// parameters and techniques, the parameters (typedef, value, flags,
// annotations), the techniques (name, annotations, passes of states), then
// the strings and the resources.
bool WebEffect::Load(const unsigned char *bytes, size_t size)
{
    DWORD tag, start;
    if (size < 8)
        return false;
    memcpy(&tag, bytes, 4);
    memcpy(&start, bytes + 4, 4);
    if (tag != 0xfeff0901)
        return false;
    FxReader file(bytes + 8, size - 8);
    size_t at = start;
    DWORD parameters = file.At(at);
    DWORD techniques = file.At(at + 4);
    at += 16;   // and two words: one unknown, the count of objects
    if (!file.ok() || parameters > 4096 || techniques > 4096)
        return false;
    m_parameters.resize(parameters);
    for (FxParameter &parameter : m_parameters) {
        size_t typeOffset = file.At(at);
        size_t valueOffset = file.At(at + 4);
        parameter.flags = file.At(at + 8);
        parameter.annotations = file.At(at + 12);
        at += 16 + 8 * parameter.annotations;
        if (!ReadType(file, typeOffset, parameter.type) || !ReadValue(file, valueOffset, parameter))
            return false;
    }
    m_techniques.resize(techniques);
    for (FxTechnique &technique : m_techniques) {
        technique.name = file.Name(file.At(at));
        technique.annotations = file.At(at + 4);
        DWORD passes = file.At(at + 8);
        at += 12 + 8 * technique.annotations;
        if (!file.ok() || passes > 4096)
            return false;
        technique.passes.resize(passes);
        for (FxPass &pass : technique.passes) {
            pass.name = file.Name(file.At(at));
            pass.annotations = file.At(at + 4);
            DWORD states = file.At(at + 8);
            at += 12 + 8 * pass.annotations;
            if (!file.ok() || states > 4096)
                return false;
            pass.states.resize(states);
            for (FxState &state : pass.states)
                if (!ReadState(file, at, state))
                    return false;
        }
    }
    DWORD strings = file.At(at);
    DWORD resources = file.At(at + 4);
    at += 8;
    for (DWORD i = 0; i < strings && file.ok(); i++) {
        at += 4;    // the string's object number
        file.Block(at);
    }
    for (DWORD i = 0; i < resources && file.ok(); i++)
        if (!ReadResource(file, at))
            return false;
    if (!m_techniques.empty())
        m_technique = &m_techniques[0];
    return file.ok();
}

// --- parameters -----------------------------------------------------------------------------

int WebEffect::ParameterIndex(const char *name) const
{
    for (size_t i = 0; i < m_parameters.size(); i++)
        if (m_parameters[i].type.name == name)
            return (int)i;
    return -1;
}

// A handle is the address of the parameter, or, as D3DX takes it too, its
// name.
FxParameter *WebEffect::Parameter(D3DXHANDLE handle)
{
    if (handle == NULL)
        return NULL;
    for (FxParameter &parameter : m_parameters)
        if (handle == (D3DXHANDLE)&parameter)
            return &parameter;
    int index = ParameterIndex(handle);
    return index >= 0 ? &m_parameters[index] : NULL;
}

HRESULT WINAPI WebEffect::GetDesc(D3DXEFFECT_DESC *description)
{
    description->Creator = NULL;
    description->Parameters = (UINT)m_parameters.size();
    description->Techniques = (UINT)m_techniques.size();
    description->Functions = 0;
    return D3D_OK;
}

HRESULT WINAPI WebEffect::GetParameterDesc(D3DXHANDLE handle, D3DXPARAMETER_DESC *description)
{
    FxParameter *parameter = Parameter(handle);
    if (parameter == NULL)
        return D3DERR_INVALIDCALL;
    const FxType &type = parameter->type;
    description->Name = type.name.c_str();
    description->Semantic = type.semantic.empty() ? NULL : type.semantic.c_str();
    description->Class = (D3DXPARAMETER_CLASS)type.klass;
    description->Type = (D3DXPARAMETER_TYPE)type.type;
    description->Rows = type.rows;
    description->Columns = type.columns;
    description->Elements = type.elements;
    description->Annotations = parameter->annotations;
    description->StructMembers = (UINT)type.members.size();
    description->Flags = parameter->flags;
    description->Bytes = type.Numeric() ? type.Count() * 4 : (type.elements != 0 ? type.elements : 1) * 4;
    return D3D_OK;
}

D3DXHANDLE WINAPI WebEffect::GetParameter(D3DXHANDLE parent, UINT index)
{
    if (parent != NULL) {
        Deferred("the members of an effect's parameters");
        return NULL;
    }
    return index < m_parameters.size() ? (D3DXHANDLE)&m_parameters[index] : NULL;
}

D3DXHANDLE WINAPI WebEffect::GetParameterByName(D3DXHANDLE parent, LPCSTR name)
{
    if (parent != NULL) {
        Deferred("the members of an effect's parameters");
        return NULL;
    }
    int index = name != NULL ? ParameterIndex(name) : -1;
    return index >= 0 ? (D3DXHANDLE)&m_parameters[index] : NULL;
}

D3DXHANDLE WINAPI WebEffect::GetTechniqueByName(LPCSTR name)
{
    for (FxTechnique &technique : m_techniques)
        if (name != NULL && technique.name == name)
            return (D3DXHANDLE)&technique;
    return NULL;
}

HRESULT WINAPI WebEffect::SetBool(D3DXHANDLE handle, BOOL value)
{
    FxParameter *parameter = Parameter(handle);
    if (parameter == NULL || !parameter->type.Numeric() || parameter->value.empty())
        return D3DERR_INVALIDCALL;
    parameter->value[0] = FromFloat(value ? 1.0f : 0.0f, parameter->type.type);
    return D3D_OK;
}

HRESULT WINAPI WebEffect::SetFloatArray(D3DXHANDLE handle, const float *values, UINT count)
{
    FxParameter *parameter = Parameter(handle);
    if (parameter == NULL || !parameter->type.Numeric())
        return D3DERR_INVALIDCALL;
    for (UINT i = 0; i < count && i < parameter->value.size(); i++)
        parameter->value[i] = FromFloat(values[i], parameter->type.type);
    return D3D_OK;
}

HRESULT WINAPI WebEffect::SetInt(D3DXHANDLE handle, INT value)
{
    FxParameter *parameter = Parameter(handle);
    if (parameter == NULL || !parameter->type.Numeric() || parameter->value.empty())
        return D3DERR_INVALIDCALL;
    parameter->value[0] = parameter->type.type == D3DXPT_INT ? (DWORD)value
                                                              : FromFloat((float)value, parameter->type.type);
    return D3D_OK;
}

HRESULT WINAPI WebEffect::SetFloat(D3DXHANDLE handle, FLOAT value)
{
    return SetFloatArray(handle, &value, 1);
}

HRESULT WINAPI WebEffect::SetVector(D3DXHANDLE handle, const D3DXVECTOR4 *vector)
{
    return SetFloatArray(handle, &vector->x, 4);
}

// A matrix parameter keeps its rows (or, of the columns class, its columns)
// one after the other, as many as its type has.
HRESULT WINAPI WebEffect::SetMatrix(D3DXHANDLE handle, const D3DXMATRIX *matrix)
{
    FxParameter *parameter = Parameter(handle);
    if (parameter == NULL || !parameter->type.Numeric())
        return D3DERR_INVALIDCALL;
    const FxType &type = parameter->type;
    bool columns = type.klass == D3DXPC_MATRIX_COLUMNS;
    UINT outer = columns ? type.columns : type.rows;
    UINT inner = columns ? type.rows : type.columns;
    for (UINT i = 0; i < outer && i < 4; i++)
        for (UINT j = 0; j < inner && j < 4; j++) {
            UINT index = i * inner + j;
            if (index < parameter->value.size())
                parameter->value[index] = FromFloat(columns ? matrix->m[j][i] : matrix->m[i][j], type.type);
        }
    return D3D_OK;
}

HRESULT WINAPI WebEffect::SetTexture(D3DXHANDLE handle, LPDIRECT3DBASETEXTURE9 texture)
{
    FxParameter *parameter = Parameter(handle);
    if (parameter == NULL || !parameter->type.Texture())
        return D3DERR_INVALIDCALL;
    parameter->texture = texture;
    return D3D_OK;
}

// --- running the passes -----------------------------------------------------------------------

HRESULT WINAPI WebEffect::SetTechnique(D3DXHANDLE handle)
{
    for (FxTechnique &technique : m_techniques) {
        if (handle == (D3DXHANDLE)&technique || (handle != NULL && technique.name == handle)) {
            m_technique = &technique;
            return D3D_OK;
        }
    }
    return D3DERR_INVALIDCALL;
}

HRESULT WINAPI WebEffect::Begin(UINT *passes, DWORD flags)
{
    if (m_technique == NULL)
        return D3DERR_INVALIDCALL;
    if (passes != NULL)
        *passes = (UINT)m_technique->passes.size();
    m_saved = !(flags & D3DXFX_DONOTSAVESTATE);
    if (m_saved)
        m_state = WebSaveState(WebDeviceOf(m_device));
    return D3D_OK;
}

HRESULT WINAPI WebEffect::End()
{
    if (m_saved)
        WebRestoreState(WebDeviceOf(m_device), m_state);
    m_pass = NULL;
    m_saved = false;
    m_state = WebDeviceState();
    return D3D_OK;
}

// The pass's states in their order, then the samplers of the shaders it set,
// then the parameters as the shaders' constants.
HRESULT WINAPI WebEffect::BeginPass(UINT index)
{
    if (m_technique == NULL || index >= m_technique->passes.size())
        return D3DERR_INVALIDCALL;
    const FxPass &pass = m_technique->passes[index];
    for (const FxState &state : pass.states)
        Apply(state);
    ApplyParameters(pass);
    m_pass = &pass;
    return D3D_OK;
}

HRESULT WINAPI WebEffect::CommitChanges()
{
    if (m_pass == NULL)
        return D3DERR_INVALIDCALL;
    ApplyParameters(*m_pass);
    return D3D_OK;
}

// The samplers of the shaders the pass set, then the parameters as the
// shaders' constants: four floats each, sixteen for a 4x4 matrix.
void WebEffect::ApplyParameters(const FxPass &pass)
{
    for (const FxState &state : pass.states)
        if (state.operation == kVertexShader || state.operation == kPixelShader)
            ApplySamplers(state.shader);
    std::vector<WebConstant> constants;
    for (const FxParameter &parameter : m_parameters) {
        if (!parameter.type.Numeric() || parameter.value.empty())
            continue;
        WebConstant constant;
        constant.name = parameter.type.name;
        memset(constant.value, 0, sizeof constant.value);
        constant.count = parameter.type.elements == 0 && parameter.type.rows == 4 && parameter.type.columns == 4
                             && parameter.value.size() >= 16 ? 16 : 4;
        for (size_t i = 0; i < (size_t)constant.count && i < parameter.value.size(); i++)
            constant.value[i] = AsFloat(parameter.value[i], parameter.type.type);
        constants.push_back(constant);
    }
    WebSetConstants(WebDeviceOf(m_device), constants);
}

void WebEffect::Apply(const FxState &state)
{
    WebDevice *device = WebDeviceOf(m_device);
    if (state.operation < kRenderStates) {
        for (const auto &entry : s_renderStates) {
            if (entry.operation == state.operation) {
                WebSetRenderState(device, entry.state, Evaluate(state));
                return;
            }
        }
    }
    else if (state.operation == kVertexShader || state.operation == kPixelShader) {
        if (state.shader != NULL)
            WebSetShader(device, state.shader);
        return;
    }
    else if (state.operation == kTexture) {
        FxParameter *texture = state.parameter >= 0 ? &m_parameters[state.parameter] : NULL;
        WebSetTexture(device, state.index, texture != NULL ? texture->texture.get() : NULL);
        return;
    }
    else if (state.operation >= kFirstSamplerState && state.operation <= kLastSamplerState) {
        WebSetSamplerState(device, state.index, (D3DSAMPLERSTATETYPE)(state.operation - kTexture), Evaluate(state));
        return;
    }
    char text[64];
    snprintf(text, sizeof text, "effect state %u", (unsigned int)state.operation);
    static std::vector<std::string> reported;
    for (const std::string &done : reported)
        if (done == text)
            return;
    reported.push_back(text);
    Deferred(reported.back().c_str());
}

// For each sampler a shader names (its constant table), the sampler
// parameter of that name sets its texture and states on the sampler's
// register.
void WebEffect::ApplySamplers(const WebShader *shader)
{
    if (shader == NULL || !shader->pixel)
        return;
    WebDevice *device = WebDeviceOf(m_device);
    for (const WebShader::Sampler &sampler : shader->samplers) {
        int index = ParameterIndex(sampler.name.c_str());
        if (index < 0 || !m_parameters[index].type.Sampler())
            continue;
        for (const FxState &state : m_parameters[index].states) {
            if (state.operation == kTexture) {
                FxParameter *texture = state.parameter >= 0 ? &m_parameters[state.parameter] : NULL;
                WebSetTexture(device, sampler.reg, texture != NULL ? texture->texture.get() : NULL);
            }
            else if (state.operation >= kFirstSamplerState && state.operation <= kLastSamplerState)
                WebSetSamplerState(device, sampler.reg, (D3DSAMPLERSTATETYPE)(state.operation - kTexture),
                                   Evaluate(state));
        }
    }
}

// A state's value, in its type.
DWORD WebEffect::Evaluate(const FxState &state)
{
    if (state.parameter >= 0) {
        const FxParameter &parameter = m_parameters[state.parameter];
        if (parameter.value.empty())
            return 0;
        if (parameter.type.type == state.type.type)
            return parameter.value[0];
        return FromFloat(AsFloat(parameter.value[0], parameter.type.type), state.type.type);
    }
    if (!state.expression.empty())
        return FromFloat(RunExpression(state.expression), state.type.type);
    return state.value;
}

// --- expressions ------------------------------------------------------------------------------

// An expression (FXLC) of a state: a "tx" token stream whose comments hold a
// constant table (CTAB: the parameters it reads, as registers of four
// floats), the literals (CLIT, doubles) and the instructions (FXLC). Each
// instruction works on a number of components; its operands are offsets, in
// components, into one of the tables (1 literals, 2 parameters, 4 output, 7
// temporaries). The state takes output component 0.
float WebEffect::RunExpression(const std::vector<unsigned char> &expression)
{
    const unsigned char *bytes = expression.data();
    size_t size = expression.size() & ~3u;
    std::vector<float> literals, inputs, temporaries(64, 0.0f), outputs(16, 0.0f);
    const unsigned char *code = NULL;
    size_t codeSize = 0;
    for (size_t at = 4; at + 4 <= size;) {
        DWORD token;
        memcpy(&token, bytes + at, 4);
        if ((token & 0xffff) != 0xfffe)
            break;
        size_t length = (token >> 16 & 0x7fff) * 4;
        const unsigned char *body = bytes + at + 4;
        if (at + 4 + length > size || length < 8)
            break;
        if (memcmp(body, "CLIT", 4) == 0) {
            DWORD count;
            memcpy(&count, body + 4, 4);
            for (DWORD i = 0; i < count && 8 + 8 * (i + 1) <= length; i++) {
                double value;
                memcpy(&value, body + 8 + 8 * i, 8);
                literals.push_back((float)value);
            }
        }
        else if (memcmp(body, "CTAB", 4) == 0 && length >= 32) {
            const unsigned char *table = body + 4;
            DWORD constants, info;
            memcpy(&constants, table + 12, 4);
            memcpy(&info, table + 16, 4);
            for (DWORD c = 0; c < constants && info + 20 * (c + 1) <= length - 4; c++) {
                DWORD name;
                WORD reg, count;
                memcpy(&name, table + info + 20 * c, 4);
                memcpy(&reg, table + info + 20 * c + 6, 2);
                memcpy(&count, table + info + 20 * c + 8, 2);
                if (name >= length - 4)
                    continue;
                int index = ParameterIndex((const char *)table + name);
                if (index < 0)
                    continue;
                const FxParameter &parameter = m_parameters[index];
                if (inputs.size() < (size_t)(reg + count) * 4)
                    inputs.resize((reg + count) * 4, 0.0f);
                for (size_t i = 0; i < (size_t)count * 4 && i < parameter.value.size(); i++)
                    inputs[reg * 4 + i] = AsFloat(parameter.value[i], parameter.type.type);
            }
        }
        else if (memcmp(body, "FXLC", 4) == 0) {
            code = body + 4;
            codeSize = length - 4;
        }
        at += 4 + length;
    }
    if (code == NULL)
        return 0.0f;
    auto word = [&](size_t &at) -> DWORD {
        DWORD value = 0;
        if (at + 4 <= codeSize)
            memcpy(&value, code + at, 4);
        at += 4;
        return value;
    };
    auto table = [&](DWORD which) -> std::vector<float> * {
        switch (which) {
        case 1:
            return &literals;
        case 2:
            return &inputs;
        case 4:
            return &outputs;
        case 7:
            return &temporaries;
        }
        return NULL;
    };
    size_t at = 0;
    DWORD instructions = word(at);
    for (DWORD i = 0; i < instructions && at < codeSize; i++) {
        DWORD instruction = word(at);
        DWORD operation = instruction >> 20 & 0x7ff;
        bool scalar = (instruction & 0x80000000) != 0;
        UINT components = instruction & 0xffff;
        DWORD operands = word(at) + 1;  // the inputs, then the output
        std::vector<float> *tables[4] = {NULL, NULL, NULL, NULL};
        DWORD offsets[4] = {0, 0, 0, 0};
        for (DWORD o = 0; o < operands && o < 4; o++) {
            if (word(at) != 0) {
                Deferred("effect expressions with relative addressing");
                return 0.0f;
            }
            tables[o] = table(word(at));
            offsets[o] = word(at);
        }
        if (operands > 4 || tables[operands - 1] == NULL)
            return 0.0f;
        for (UINT c = 0; c < components; c++) {
            float in[3] = {0.0f, 0.0f, 0.0f};
            for (DWORD o = 0; o + 1 < operands; o++) {
                // A scalar instruction applies its first input's one component to every one.
                size_t offset = offsets[o] + (scalar && o == 0 ? 0 : c);
                if (tables[o] != NULL && offset < tables[o]->size())
                    in[o] = (*tables[o])[offset];
            }
            float out;
            switch (operation) {
            case 0x100: out = in[0]; break;                                     // mov
            case 0x101: out = -in[0]; break;                                    // neg
            case 0x103: out = 1.0f / in[0]; break;                              // rcp
            case 0x104: out = in[0] - floorf(in[0]); break;                     // frc
            case 0x105: out = exp2f(in[0]); break;                              // exp
            case 0x106: out = log2f(in[0]); break;                              // log
            case 0x107: out = 1.0f / sqrtf(in[0]); break;                       // rsq
            case 0x108: out = sinf(in[0]); break;                               // sin
            case 0x109: out = cosf(in[0]); break;                               // cos
            case 0x200: case 0xa00: out = fminf(in[0], in[1]); break;           // min
            case 0x201: case 0xa01: out = fmaxf(in[0], in[1]); break;           // max
            case 0x202: case 0xa02: out = in[0] < in[1] ? 1.0f : 0.0f; break;   // lt
            case 0x203: case 0xa03: out = in[0] >= in[1] ? 1.0f : 0.0f; break;  // ge
            case 0x204: case 0xa04: out = in[0] + in[1]; break;                 // add
            case 0x205: case 0xa05: out = in[0] * in[1]; break;                 // mul
            case 0x208: case 0xa08: out = in[0] / in[1]; break;                 // div
            case 0x300: out = in[0] >= 0.0f ? in[1] : in[2]; break;             // cmp
            case 0x301: out = in[0] != 0.0f ? in[1] : in[2]; break;             // movc
            default:
                Deferred("effect expressions with operations other than arithmetic");
                return 0.0f;
            }
            std::vector<float> &output = *tables[operands - 1];
            if (offsets[operands - 1] + c < output.size())
                output[offsets[operands - 1] + c] = out;
        }
    }
    return outputs[0];
}

// --- effects built in -----------------------------------------------------------------------

// The game's five effects as their files describe them (the parameters with
// their defaults, the samplers' states, each technique's one pass and its
// states), for data without the .fxo files (the demo, docs/web-assets.md).
// A shader is named by its bytecode's hash, which d3d9.cpp's table of
// translations knows; a state the file computes by an expression that only
// copies a parameter (CopyDirect's and UIOverlay's alpha switches) takes the
// parameter. A file that is there is read instead, as before.

// The operations of the states used, by their number in D3DX's table.
enum {
    FxFillMode = 1,
    FxAlphaTestEnable = 4,
    FxSrcBlend = 6,
    FxDestBlend = 7,
    FxAlphaRef = 10,
    FxAlphaFunc = 11,
    FxAlphaBlendEnable = 13,
    FxColorWriteEnable = 73,
    FxBlendOp = 75,
    FxAddressU = kTexture + D3DSAMP_ADDRESSU,
    FxAddressV = kTexture + D3DSAMP_ADDRESSV,
    FxMagFilter = kTexture + D3DSAMP_MAGFILTER,
    FxMinFilter = kTexture + D3DSAMP_MINFILTER,
    FxMipFilter = kTexture + D3DSAMP_MIPFILTER
};

static FxType BuiltInType(DWORD type, DWORD klass, DWORD rows, DWORD columns)
{
    FxType made;
    made.type = type;
    made.klass = klass;
    made.elements = 0;
    made.rows = rows;
    made.columns = columns;
    return made;
}

static FxState BuiltInState(DWORD operation, DWORD index, DWORD type, DWORD value)
{
    FxState state;
    state.operation = operation;
    state.index = index;
    state.type = BuiltInType(type, type == D3DXPT_TEXTURE || type >= FxPixelShader ? D3DXPC_OBJECT : D3DXPC_SCALAR,
                             1, 1);
    state.value = value;
    state.parameter = -1;
    state.shader = NULL;
    return state;
}

void WebEffect::AddNumber(const char *name, DWORD type, DWORD klass, DWORD rows, DWORD columns,
                          std::initializer_list<float> values)
{
    m_parameters.push_back(FxParameter());
    FxParameter &parameter = m_parameters.back();
    parameter.type = BuiltInType(type, klass, rows, columns);
    parameter.type.name = name;
    parameter.flags = 0;
    parameter.annotations = 0;
    for (float value : values)
        parameter.value.push_back(FromFloat(value, type));
    parameter.value.resize(parameter.type.Count(), FromFloat(0.0f, type));
}

void WebEffect::AddTexture(const char *name)
{
    m_parameters.push_back(FxParameter());
    FxParameter &parameter = m_parameters.back();
    parameter.type = BuiltInType(D3DXPT_TEXTURE, D3DXPC_OBJECT, 0, 0);
    parameter.type.name = name;
    parameter.flags = 0;
    parameter.annotations = 0;
}

// A sampler: its texture, then its states (operation, value).
void WebEffect::AddSampler(const char *name, const char *texture,
                           std::initializer_list<std::pair<DWORD, DWORD>> states)
{
    FxParameter parameter;
    parameter.type = BuiltInType(FxSampler, D3DXPC_OBJECT, 0, 0);
    parameter.type.name = name;
    parameter.flags = 0;
    parameter.annotations = 0;
    parameter.states.push_back(BuiltInState(kTexture, 256, D3DXPT_TEXTURE, 0));
    parameter.states.back().parameter = ParameterIndex(texture);
    for (const auto &state : states)
        parameter.states.push_back(BuiltInState(state.first, 256, D3DXPT_INT, state.second));
    m_parameters.push_back(parameter);
}

// A technique of one pass, P0, which the states after it fill.
void WebEffect::AddTechnique(const char *name)
{
    m_techniques.push_back(FxTechnique());
    m_techniques.back().name = name;
    m_techniques.back().annotations = 0;
    m_techniques.back().passes.resize(1);
    m_techniques.back().passes[0].name = "P0";
    m_techniques.back().passes[0].annotations = 0;
}

void WebEffect::AddState(DWORD operation, DWORD value)
{
    m_techniques.back().passes[0].states.push_back(BuiltInState(operation, 0, D3DXPT_INT, value));
}

void WebEffect::AddStateFrom(DWORD operation, const char *parameter)
{
    m_techniques.back().passes[0].states.push_back(BuiltInState(operation, 0, D3DXPT_BOOL, 0));
    m_techniques.back().passes[0].states.back().parameter = ParameterIndex(parameter);
}

void WebEffect::AddShader(bool pixel, DWORD hash, std::initializer_list<WebShader::Sampler> samplers)
{
    m_shaders.push_back(std::unique_ptr<WebShader>(new WebShader(pixel, hash, samplers)));
    FxState state = BuiltInState(pixel ? kPixelShader : kVertexShader, 0, pixel ? FxPixelShader : FxVertexShader, 0);
    state.shader = m_shaders.back().get();
    m_techniques.back().passes[0].states.push_back(state);
}

bool WebEffect::LoadBuiltIn(const char *path)
{
    const char *name = path;
    for (const char *at = path; *at != '\0'; at++)
        if (*at == '/' || *at == '\\')
            name = at + 1;
    const DWORD transformed = 0xcbb34a63;   // every effect's vs_2_0 but the terrain's and water's
    const DWORD clamp = D3DTADDRESS_CLAMP, point = D3DTEXF_POINT, linear = D3DTEXF_LINEAR;
    if (strcasecmp(name, "CombineTerrainSprite.fxo") == 0) {
        AddTexture("g_TerrainTexture");
        AddTexture("g_TerrainAttributeTexture");
        AddTexture("g_SpriteTexture");
        AddTexture("g_PaletteTexture");
        AddTexture("g_AttributeTexture");
        AddNumber("g_ShadowScalar", D3DXPT_FLOAT, D3DXPC_SCALAR, 1, 1, {0.3f});
        AddNumber("g_SpriteBufferSize", D3DXPT_FLOAT, D3DXPC_VECTOR, 1, 2, {0.0f, 0.0f});
        AddNumber("g_FogWeakness", D3DXPT_FLOAT, D3DXPC_SCALAR, 1, 1, {0.65f});
        AddNumber("g_Shadows", D3DXPT_BOOL, D3DXPC_SCALAR, 1, 1, {0.0f});
        AddNumber("vLightColorDiffuse", D3DXPT_FLOAT, D3DXPC_VECTOR, 1, 3, {1.25f, 1.1f, 1.0f});
        AddNumber("vLightColorAmbient", D3DXPT_FLOAT, D3DXPC_VECTOR, 1, 3, {0.3f, 0.3f, 0.35f});
        AddNumber("vLightColorBase", D3DXPT_FLOAT, D3DXPC_VECTOR, 1, 3, {0.05f, 0.1f, 0.15f});
        const char *samplers[][2] = {{"TerrainTextureSampler", "g_TerrainTexture"},
                                     {"TerrainAttributeSampler", "g_TerrainAttributeTexture"},
                                     {"SpriteTextureSampler", "g_SpriteTexture"},
                                     {"AttributeTextureSampler", "g_AttributeTexture"},
                                     {"PaletteSampler", "g_PaletteTexture"}};
        for (const auto &sampler : samplers)
            AddSampler(sampler[0], sampler[1], {{FxMipFilter, point}, {FxMinFilter, point}, {FxMagFilter, point},
                                                {FxAddressU, clamp}, {FxAddressV, clamp}});
        const struct {
            const char *name;
            DWORD hash;
        } techniques[] = {{"Default", 0x46db7b5d}, {"NoShadowAA", 0x19c6b5d2}, {"AllVisible", 0x68dd0221}};
        for (const auto &technique : techniques) {
            AddTechnique(technique.name);
            AddShader(false, transformed, {});
            AddShader(true, technique.hash, {{"AttributeTextureSampler", 3}, {"PaletteSampler", 4},
                                             {"SpriteTextureSampler", 2}, {"TerrainAttributeSampler", 1},
                                             {"TerrainTextureSampler", 0}});
        }
        AddTechnique("DebugAttribute");
        AddShader(false, transformed, {});
        AddShader(true, 0x40392cea, {{"AttributeTextureSampler", 0}});
    }
    else if (strcasecmp(name, "CopyDirect.fxo") == 0) {
        AddTexture("g_Texture");
        AddNumber("g_AlphaEnable", D3DXPT_BOOL, D3DXPC_SCALAR, 1, 1, {0.0f});
        AddNumber("g_fGamma", D3DXPT_FLOAT, D3DXPC_SCALAR, 1, 1, {1.0f});
        AddSampler("TextureSampler", "g_Texture", {{FxMipFilter, point}, {FxMinFilter, linear}, {FxMagFilter, linear}});
        AddTechnique("RenderScene");
        AddStateFrom(FxAlphaTestEnable, "g_AlphaEnable");
        AddState(FxAlphaRef, 128);
        AddState(FxAlphaFunc, D3DCMP_GREATEREQUAL);
        AddShader(false, transformed, {});
        AddShader(true, 0xeb8e5962, {{"TextureSampler", 0}});
    }
    else if (strcasecmp(name, "Terrain.fxo") == 0) {
        AddNumber("g_mapWidth", D3DXPT_FLOAT, D3DXPC_SCALAR, 1, 1, {1.0f});
        AddNumber("g_mapHeight", D3DXPT_FLOAT, D3DXPC_SCALAR, 1, 1, {1.0f});
        AddTexture("g_TileTexture");
        AddTexture("g_VisibilityTexture");
        AddTexture("g_BlendTexture");
        AddTexture("g_LightmapTexture");
        AddNumber("g_mWorldViewProjection", D3DXPT_FLOAT, D3DXPC_MATRIX_ROWS, 4, 4, {});
        AddNumber("g_SelectionIntensity", D3DXPT_FLOAT, D3DXPC_SCALAR, 1, 1, {0.1f});
        AddSampler("TerrainTextureSampler", "g_TileTexture",
                   {{FxMipFilter, point}, {FxMinFilter, point}, {FxMagFilter, point}});
        const char *samplers[][2] = {{"VisibilityTextureSampler", "g_VisibilityTexture"},
                                     {"BlendTextureSampler", "g_BlendTexture"},
                                     {"LightmapSampler", "g_LightmapTexture"}};
        for (const auto &sampler : samplers)
            AddSampler(sampler[0], sampler[1], {{FxMipFilter, point}, {FxMinFilter, linear}, {FxMagFilter, linear},
                                                {FxAddressU, clamp}, {FxAddressV, clamp}});
        const DWORD vertex = 0x69362d62;
        AddTechnique("SolidTiles");
        AddShader(false, vertex, {});
        AddShader(true, 0x3a11a985, {{"TerrainTextureSampler", 0}});
        AddTechnique("BlendTiles");
        AddState(FxAlphaBlendEnable, TRUE);
        AddState(FxSrcBlend, D3DBLEND_SRCALPHA);
        AddState(FxDestBlend, D3DBLEND_INVSRCALPHA);
        AddState(FxBlendOp, D3DBLENDOP_ADD);
        AddState(FxColorWriteEnable, 7);
        AddShader(false, 0x2586fcde, {});
        AddShader(true, 0x9160a939, {{"BlendTextureSampler", 1}, {"TerrainTextureSampler", 0}});
        AddTechnique("Selected");
        AddState(FxAlphaBlendEnable, TRUE);
        AddState(FxSrcBlend, D3DBLEND_ONE);
        AddState(FxDestBlend, D3DBLEND_ONE);
        AddState(FxBlendOp, D3DBLENDOP_ADD);
        AddShader(false, vertex, {});
        AddShader(true, 0xb2a2fb27, {});
        AddTechnique("DebugLightmap");
        AddShader(false, vertex, {});
        AddShader(true, 0xecb234b8, {});
        AddTechnique("Wireframe");
        AddState(FxFillMode, 2);         // D3DFILL_WIREFRAME
        AddState(FxAlphaBlendEnable, TRUE);
        AddState(FxSrcBlend, D3DBLEND_SRCALPHA);
        AddState(FxDestBlend, D3DBLEND_INVSRCALPHA);
        AddState(FxBlendOp, D3DBLENDOP_ADD);
        AddShader(false, vertex, {});
        AddShader(true, 0x404d5ff0, {});
        AddTechnique("Attributes");
        AddShader(false, vertex, {});
        AddShader(true, 0x0f23fdb7, {{"LightmapSampler", 1}, {"VisibilityTextureSampler", 0}});
    }
    else if (strcasecmp(name, "UIOverlay.fxo") == 0) {
        AddTexture("g_Texture");
        AddNumber("g_AlphaBlendEnable", D3DXPT_BOOL, D3DXPC_SCALAR, 1, 1, {0.0f});
        AddNumber("g_AlphaTestEnable", D3DXPT_BOOL, D3DXPC_SCALAR, 1, 1, {0.0f});
        AddSampler("TextureSampler", "g_Texture", {{FxMipFilter, point}, {FxMinFilter, linear}, {FxMagFilter, linear}});
        AddTechnique("RenderScene");
        AddStateFrom(FxAlphaBlendEnable, "g_AlphaBlendEnable");
        AddStateFrom(FxAlphaTestEnable, "g_AlphaTestEnable");
        AddState(FxAlphaRef, 255);
        AddState(FxAlphaFunc, D3DCMP_LESS);
        AddState(FxSrcBlend, D3DBLEND_ONE);
        AddState(FxDestBlend, D3DBLEND_SRCALPHA);
        AddState(FxBlendOp, D3DBLENDOP_ADD);
        AddShader(false, transformed, {});
        AddShader(true, 0xe327014f, {{"TextureSampler", 0}});
    }
    else if (strcasecmp(name, "Water.fxo") == 0) {
        AddNumber("g_mapWidth", D3DXPT_FLOAT, D3DXPC_SCALAR, 1, 1, {1.0f});
        AddNumber("g_mapHeight", D3DXPT_FLOAT, D3DXPC_SCALAR, 1, 1, {1.0f});
        AddNumber("g_ScaleOffsetA", D3DXPT_FLOAT, D3DXPC_VECTOR, 1, 4, {0.0625f, 0.0625f, 0.0f, 0.0f});
        AddNumber("g_ScaleOffsetB", D3DXPT_FLOAT, D3DXPC_VECTOR, 1, 4, {0.0625f, 0.0625f, 0.0f, 0.0f});
        AddNumber("g_EyePos", D3DXPT_FLOAT, D3DXPC_VECTOR, 1, 3, {});
        const char *textures[] = {"g_NormalTextureA", "g_NormalTextureB", "g_NormalTextureC", "g_NormalTextureD",
                                  "g_VisibilityTexture", "g_WaterDepthTexture", "g_SkyHemisphereTexture"};
        for (const char *texture : textures)
            AddTexture(texture);
        AddNumber("g_mWorldViewProjection", D3DXPT_FLOAT, D3DXPC_MATRIX_ROWS, 4, 4, {});
        const char *wrapped[][2] = {{"NormalMapSamplerA", "g_NormalTextureA"}, {"NormalMapSamplerB", "g_NormalTextureB"},
                                    {"NormalMapSamplerC", "g_NormalTextureC"}, {"NormalMapSamplerD", "g_NormalTextureD"},
                                    {"SkyHemisphereSampler", "g_SkyHemisphereTexture"}};
        for (const auto &sampler : wrapped)
            AddSampler(sampler[0], sampler[1], {{FxMipFilter, point}, {FxMinFilter, linear}, {FxMagFilter, linear}});
        const char *clamped[][2] = {{"VisibilityTextureSampler", "g_VisibilityTexture"},
                                    {"WaterDepthTextureSampler", "g_WaterDepthTexture"}};
        for (const auto &sampler : clamped)
            AddSampler(sampler[0], sampler[1], {{FxMipFilter, point}, {FxMinFilter, linear}, {FxMagFilter, linear},
                                                {FxAddressU, clamp}, {FxAddressV, clamp}});
        AddTechnique("Default");
        AddState(FxAlphaBlendEnable, TRUE);
        AddState(FxSrcBlend, D3DBLEND_ONE);
        AddState(FxDestBlend, D3DBLEND_ONE);
        AddState(FxBlendOp, D3DBLENDOP_ADD);
        AddState(FxColorWriteEnable, 7);
        AddShader(false, 0x9a9057df, {});
        AddShader(true, 0x7a24ea7a, {{"NormalMapSamplerA", 0}, {"NormalMapSamplerB", 1}, {"NormalMapSamplerC", 2},
                                     {"NormalMapSamplerD", 3}, {"SkyHemisphereSampler", 4},
                                     {"VisibilityTextureSampler", 5}, {"WaterDepthTextureSampler", 6}});
    }
    else
        return false;
    m_technique = &m_techniques[0];
    return true;
}

// --- the effect file -------------------------------------------------------------------------------

// Reads a compiled effect (the game's .fxo files, through its path as it
// gives it); one in source form would need the HLSL compiler. Without the
// file, one of the game's five effects is built in (LoadBuiltIn).
extern "C" HRESULT WINAPI D3DXCreateEffectFromFileA(LPDIRECT3DDEVICE9 device, LPCSTR path, const D3DXMACRO *,
                                                    LPD3DXINCLUDE, DWORD, LPD3DXEFFECTPOOL, LPD3DXEFFECT *effect,
                                                    LPD3DXBUFFER *errors)
{
    *effect = NULL;
    if (errors != NULL)
        *errors = NULL;
    if (device == NULL || path == NULL)
        return D3DERR_INVALIDCALL;
    std::vector<unsigned char> data;
    if (!WebReadFile(path, data)) {
        // No file: the effect built in of that name, if there is one.
        WebEffect *builtIn = new WebEffect(device);
        if (!builtIn->LoadBuiltIn(path)) {
            builtIn->Release();
            return D3DERR_NOTAVAILABLE;
        }
        printf("D3DXCreateEffectFromFileA: %s is not there; the effect built in is used\n", path);
        *effect = builtIn;
        return D3D_OK;
    }
    WebEffect *made = new WebEffect(device);
    if (!made->Load(data.data(), data.size())) {
        made->Release();
        printf("D3DXCreateEffectFromFileA: %s is not a compiled effect (fx_2_0) that can be read\n", path);
        return E_FAIL;
    }
    *effect = made;
    return D3D_OK;
}
