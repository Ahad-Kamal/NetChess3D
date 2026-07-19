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

//-----------------------------------------------------------------------------------------------
cbuffer BlurConstants : register( b5 )
{
	float2 c_texelSize;
	float2 c_smallerTexelSize;
	float c_lerpT;
	unsigned int c_sampleCount;
	float2 BLUR_EMPTY_PADDING;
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
Texture2D sourceTexture : register( t0 );
Texture2D secondaryTexture : register( t1 );

//------------------------------------------------------------------------------------------------
SamplerState linearSampler : register( s0 );

//-----------------------------------------------------------------------------------------------
//A   B
// CDE 
// FGH 
// IJK 
//L   M
float3 DownSample( float2 uv )
{
	float3 A = sourceTexture.Sample( linearSampler, uv + float2( -2, -2 ) * c_texelSize ).rgb;
	float3 B = sourceTexture.Sample( linearSampler, uv + float2( 2, -2 ) * c_texelSize ).rgb;
	
	float3 C = sourceTexture.Sample( linearSampler, uv + float2( -1, -1 ) * c_texelSize ).rgb;
	float3 D = sourceTexture.Sample( linearSampler, uv + float2( 0, -1 ) * c_texelSize ).rgb;
	float3 E = sourceTexture.Sample( linearSampler, uv + float2( 1, -1 ) * c_texelSize ).rgb;
	
    float3 F = sourceTexture.Sample( linearSampler, uv + float2( -1, 0 ) * c_texelSize ).rgb;
    float3 G = sourceTexture.Sample( linearSampler, uv ).rgb;
    float3 H = sourceTexture.Sample( linearSampler, uv + float2( 1, 0 ) * c_texelSize ).rgb;
	
    float3 I = sourceTexture.Sample( linearSampler, uv + float2( -1, 1 ) * c_texelSize ).rgb;
    float3 J = sourceTexture.Sample( linearSampler, uv + float2( 0, 1 ) * c_texelSize ).rgb;
    float3 K = sourceTexture.Sample( linearSampler, uv + float2( 1, 1 ) * c_texelSize ).rgb;
	
    float3 L = sourceTexture.Sample( linearSampler, uv + float2( -2, 2 ) * c_texelSize ).rgb;
    float3 M = sourceTexture.Sample( linearSampler, uv + float2( 2, 2 ) * c_texelSize ).rgb;
	
	return ( ( A+B+C+E+I+K+L+M ) * 0.03125f ) + ( ( D+F+H+J ) * 0.0625f ) + ( G * 0.5f );
}

//-----------------------------------------------------------------------------------------------
//ABC
//DEF
//GHI
float3 UpSample( float2 uv )
{
    float3 A = secondaryTexture.Sample( linearSampler, uv + float2( -1, -1 ) * c_smallerTexelSize ).rgb;
    float3 B = secondaryTexture.Sample( linearSampler, uv + float2( 0, -1 ) * c_smallerTexelSize ).rgb;
    float3 C = secondaryTexture.Sample( linearSampler, uv + float2( 1, -1 ) * c_smallerTexelSize ).rgb;
	
    float3 D = secondaryTexture.Sample( linearSampler, uv + float2( -1, 0 ) * c_smallerTexelSize ).rgb;
    float3 E = secondaryTexture.Sample( linearSampler, uv ).rgb;
    float3 F = secondaryTexture.Sample( linearSampler, uv + float2( 1, 0 ) * c_smallerTexelSize ).rgb;
	
    float3 G = secondaryTexture.Sample( linearSampler, uv + float2( -1, 1 ) * c_smallerTexelSize ).rgb;
    float3 H = secondaryTexture.Sample( linearSampler, uv + float2( 0, 1 ) * c_smallerTexelSize ).rgb;
    float3 I = secondaryTexture.Sample( linearSampler, uv + float2( 1, 1 ) * c_smallerTexelSize ).rgb;
	
	return ( ( A+C+G+I ) * 0.0625f ) + ( ( B+D+F+H ) * 0.125f ) + ( E * 0.25f );
}

//------------------------------------------------------------------------------------------------
PixelInput VertexMain( VertexInput input )
{
	float4 modelPosition = float4( input.modelPosition, 1 );
	float4 worldPosition = mul( c_modelToWorldTransform, modelPosition );
	float4 cameraPosition = mul( c_worldToCameraTransform, worldPosition );
	float4 renderPosition = mul( c_cameraToRenderTransform, cameraPosition );
	float4 clipPosition = mul( c_renderToClipTransform, renderPosition );

	PixelInput vsOutput;
	vsOutput.clipPosition = clipPosition;
	vsOutput.color = input.color;
	vsOutput.uv = input.uv;
	return vsOutput;
}

//------------------------------------------------------------------------------------------------
float4 PixelMain( PixelInput input ) : SV_Target0
{
	// Blur Down
    if( c_sampleCount == 13 )
	{
		return float4( DownSample( input.uv ), 1.f );		  
	}
	
	// Blur Up
	float3 sameSize = sourceTexture.Sample( linearSampler, input.uv ).rgb;
	
	float3 smaller = UpSample( input.uv );
	
	float3 bloom = lerp( sameSize, smaller, c_lerpT );
	
	return float4( bloom, 1.f );
}