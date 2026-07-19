//------------------------------------------------------------------------------------------------
struct VertexInput
{
	float3 modelPosition : POSITION;
	float4 color : COLOR;
	float2 uv : TEXCOORD;
};

//------------------------------------------------------------------------------------------------
struct PixelInput
{
	float4 clipPosition : SV_Position;
	float4 color : COLOR;
	float2 uv : TEXCOORD;
};

//-----------------------------------------------------------------------------------------------
struct Light
{
    float4 c_color;
    float3 c_position;
    float LIGHT_EMPTY_PADDING0;
    float3 c_fwdDirection;
    float c_ambience;
    float c_minRadius;
    float c_maxRadius;
    float c_innerConeThreshold;
    float c_outerConeThreshold;
};

//------------------------------------------------------------------------------------------------
cbuffer PerFrameConstants : register( b1 )
{
    float c_time;
    int c_debugID;
    float2 PER_FRAME_EMPTY_PADDING;
};

//------------------------------------------------------------------------------------------------
cbuffer CameraConstants : register( b2 )
{
	float4x4 c_worldToCameraTransform;	// View transform
	float4x4 c_cameraToRenderTransform;	// Non-standard transform from game to DirectX conventions
	float4x4 c_renderToClipTransform;		// Projection transform
	float3 c_cameraPosition;
	float CAMERA_EMPTY_PADDING;
};

//------------------------------------------------------------------------------------------------
cbuffer ModelConstants : register( b3 )
{
	float4x4 c_modelToWorldTransform;		// Model transform
	float4 c_modelColor;
};

//------------------------------------------------------------------------------------------------
#define MAX_LIGHTS 8
cbuffer LightConstants : register( b8 )
{
    float4 c_sunColor;
    float3 c_sunDirection;
    int c_numLights;
	Light c_lights[ MAX_LIGHTS ];
};

//------------------------------------------------------------------------------------------------
Texture2D bloomTexture : register( t0 );
//Texture2D normalTexture : register( t1 );
//Texture2D specGlossEmitTexture : register( t2 );

//------------------------------------------------------------------------------------------------
SamplerState bloomSampler : register( s0 );
//SamplerState normalSampler : register( s1 );
//SamplerState specGlossEmitSampler : register( s2 );

//-----------------------------------------------------------------------------------------------
float3 EncodeXYZtoRGB( float3 xyzInput )
{
	return ( xyzInput + 1.f ) * 0.5f;
}

//-----------------------------------------------------------------------------------------------
float3 DecodeRGBtoXYZ( float3 rgbInput )
{
	return ( rgbInput * 2.f ) - 1.f;
}

//-----------------------------------------------------------------------------------------------
float RangeMap( float inValue, float inStart, float inEnd, float outStart, float outEnd )
{
    float valueFromZeroToOne = ( inValue - inStart ) / ( inEnd - inStart );
    float outValue = outStart + valueFromZeroToOne * ( outEnd - outStart );
    return outValue;
}

//-----------------------------------------------------------------------------------------------
float SmoothStep3( float t )
{
    float partC = 3 * ( t * t ) * ( 1 - t );
    float partD = t * t * t;
    return partC + partD;
}

//------------------------------------------------------------------------------------------------
PixelInput VertexMain( VertexInput input )
{
	float4 modelPosition = float4( input.modelPosition, 1 );
	float4 worldPosition = mul( c_modelToWorldTransform, modelPosition );
	float4 cameraPosition = mul( c_worldToCameraTransform, worldPosition );
	float4 renderPosition = mul( c_cameraToRenderTransform, cameraPosition );
	float4 clipPosition = mul( c_renderToClipTransform, renderPosition );

	//float4 clipPosition = float4( input.modelPosition.xy, 0.f, 1.f );
	
	PixelInput vsOutput;
	vsOutput.clipPosition = clipPosition;
	vsOutput.color = input.color;
	vsOutput.uv = input.uv;
	return vsOutput;
}

//------------------------------------------------------------------------------------------------
float4 PixelMain( PixelInput input ) : SV_Target0
{
    //float4 modelColor = c_modelColor;
	//float4 vertexColor = input.color;
	//float4 textureColor = diffuseTexture.Sample( linearSampler, input.uv );
	//
	//float ambient = 5.f;
	//
	//float3 worldNormal = normalize( input.worldNormal.xyz );
	//
	//float diffuse = c_sunColor.a * saturate( dot( worldNormal, -c_sunDirection ) );
	//
	//float4 direct = float4( ( ambient + diffuse ).xxx, 1 );
	//float4 color = direct * textureColor * vertexColor * modelColor;
	//clip( color.a - 0.01f );
	//return color;
	
	float4 bloom =  bloomTexture.Sample( bloomSampler, input.uv );
	return float4( bloom.rgb * 0.2f, 1.f );
	
	//return float4(1,0,0,1);
}