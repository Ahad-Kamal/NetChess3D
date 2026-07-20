//------------------------------------------------------------------------------------------------
struct VertexInput
{
	float3 modelPosition : POSITION;
	float4 color : COLOR;
	float2 uv : TEXCOORD;
	float3 modelTangent : TANGENT;
	float3 modelBitangent : BITANGENT;
	float3 modelNormal : NORMAL;
};

//------------------------------------------------------------------------------------------------
struct PixelInput
{
	float4 clipPosition : SV_Position;
	float4 color : COLOR;
	float2 uv : TEXCOORD;
	float3 worldPosition : WORLD_POSITION;
	float3 worldTangent : TANGENT;
	float3 worldBitangent : BITANGENT;
	float3 worldNormal : NORMAL;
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

#define PI 3.1415926535f

//------------------------------------------------------------------------------------------------
Texture2D albedoTexture : register( t0 );
Texture2D normalTexture : register( t1 );
Texture2D metallicTexture : register( t3 );
Texture2D roughnessTexture : register( t4 );
Texture2D aoTexture : register( t5 );

//------------------------------------------------------------------------------------------------
SamplerState albedoSampler : register( s0 );
SamplerState normalSampler : register( s1 );
SamplerState metallicSampler : register( s3 );
SamplerState roughnessSampler : register( s4 );
SamplerState aoSampler : register( s5 );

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

//-----------------------------------------------------------------------------------------------
// Trowbridge-Reitz GGX
float NormalDistFunction( float3 surfaceNormal, float3 halfNormal, float roughness )
{
	float a = roughness * roughness;
	float a2 = a * a;
	
	float numerator = a2;
	float denominator = PI * pow( pow( saturate( dot( surfaceNormal, halfNormal ) ), 2 ) * ( a2 - 1 ) + 1 , 2 );	
	
	return numerator / max( denominator, 0.000001f );
}

//-----------------------------------------------------------------------------------------------
// SchlickGGX
float SchlickGGX( float3 surfaceNormal, float3 viewVector, float k )
{
	float numerator = saturate( dot( surfaceNormal, viewVector ) );
	float denominator = numerator * ( 1 - k ) + k;
	
	return numerator / max( denominator, 0.000001f );
}

//-----------------------------------------------------------------------------------------------
// Smith's
float GeometryFunction( float3 surfaceNormal, float3 viewVector, float3 lightDirection, float roughness )
{
	float k = pow( roughness + 1, 2 ) / 8;
	
	float GsubV = SchlickGGX( surfaceNormal, viewVector, k );
	float GsubL = SchlickGGX( surfaceNormal, lightDirection, k );
	
	return GsubV * GsubL;
}

//-----------------------------------------------------------------------------------------------
// Fresnel-Schlick
float3 FresnelEquation( float3 halfNormal, float3 viewVector, float3 baseReflect )
{
	float3 F = baseReflect + ( 1 - baseReflect ) * pow( ( 1 - saturate( dot( halfNormal, viewVector ) ) ), 5 );
	return F;
}

//-----------------------------------------------------------------------------------------------
// Cook-Torrence
float3 BidirReflectDistFunction( float3 surfaceNormal, float3 halfNormal, float3 viewVector, float3 lightDirection, float roughness, float3 baseReflect )
{
	float3 numerator = NormalDistFunction( surfaceNormal, halfNormal, roughness ) * GeometryFunction( surfaceNormal, viewVector, lightDirection, roughness ) * FresnelEquation( halfNormal, viewVector, baseReflect );
    float NdotV = max( dot( surfaceNormal, viewVector ), 0.0f );
    float NdotL = max( dot( surfaceNormal, lightDirection ), 0.0f );

    float denominator = 4.0f * NdotV * NdotL;
	
	return numerator / max( denominator, 0.000001f );
}

//-----------------------------------------------------------------------------------------------
float3 BidirReflectDistFunction( float D, float G, float3 F, float3 surfaceNormal, float3 viewVector, float3 lightDirection )
{
    float3 numerator = D * G * F;
    float denominator = 4 * dot( viewVector, surfaceNormal ) * dot( lightDirection, surfaceNormal );
	
    return numerator / max( denominator, 0.000001f );
}

//------------------------------------------------------------------------------------------------
PixelInput VertexMain( VertexInput input )
{
	float4 modelPosition = float4( input.modelPosition, 1 );
	float4 worldPosition = mul( c_modelToWorldTransform, modelPosition );
	float4 cameraPosition = mul( c_worldToCameraTransform, worldPosition );
	float4 renderPosition = mul( c_cameraToRenderTransform, cameraPosition );
	float4 clipPosition = mul( c_renderToClipTransform, renderPosition );

	float3 worldTangent = mul( c_modelToWorldTransform, float4( input.modelTangent, 0.0f ) ).xyz;
	float3 worldBitangent = mul( c_modelToWorldTransform, float4( input.modelBitangent, 0.0f ) ).xyz;
	float3 worldNormal = mul( c_modelToWorldTransform, float4( input.modelNormal, 0.0f ) ).xyz;

	PixelInput vsOutput;
	vsOutput.clipPosition = clipPosition;
	vsOutput.color = input.color;
	vsOutput.uv = input.uv;
	vsOutput.worldPosition = worldPosition.xyz;
	vsOutput.worldTangent = worldTangent;
	vsOutput.worldBitangent = worldBitangent;
	vsOutput.worldNormal = worldNormal;
	return vsOutput;
}

//------------------------------------------------------------------------------------------------
float4 PixelMain( PixelInput input ) : SV_Target0
{
	// Get samples
	float4 albedoTexel = albedoTexture.Sample( albedoSampler, input.uv );
    float4 normalTexel = normalTexture.Sample( normalSampler, input.uv );
	float4 metallicTexel = metallicTexture.Sample( metallicSampler, input.uv );
	float4 roughnessTexel = roughnessTexture.Sample( roughnessSampler, input.uv );
	float4 aoTexel = aoTexture.Sample( aoSampler, input.uv );
	
	float metallic = metallicTexel.r;
	float roughness = roughnessTexel.r;
	float ao = aoTexel.r;
	
	// Diffuse color
    float4 surfaceColor = input.color;
    float4 modelColor = c_modelColor;
    float4 diffuseColor = albedoTexel * surfaceColor * modelColor;

	// TBN to World
    float3 worldPosition = input.worldPosition;
    float3 worldTangent = normalize( input.worldTangent );
    float3 worldBitangent = normalize( input.worldBitangent );
    float3 worldNormal = normalize( input.worldNormal );
    float3x3 tbnToWorld = float3x3( worldTangent, worldBitangent, worldNormal );

	// Micro normals
    float3 tbnMicroNormal = normalize( DecodeRGBtoXYZ( normalTexel.rgb ) );
    float3 worldMicroNormal = normalize( mul( tbnMicroNormal, tbnToWorld ) ); // surface normal
	float3 pixelToCameraNormal = normalize( c_cameraPosition - worldPosition ); // view vector
	float3 pixelToLightNormal = normalize( -c_sunDirection ); // light direction
	float3 halfNormal = normalize( pixelToLightNormal + pixelToCameraNormal );
	
	// BRDF
	float3 baseReflectivity = float3( 0.04f, 0.04f, 0.04f );
	baseReflectivity = lerp( baseReflectivity, albedoTexel.rgb, metallic );
	
	float D = NormalDistFunction( worldMicroNormal, halfNormal, roughness );
	float G = GeometryFunction( worldMicroNormal, pixelToCameraNormal, pixelToLightNormal, roughness );
	float3 F = FresnelEquation( halfNormal, pixelToCameraNormal, baseReflectivity );
	float3 specular = BidirReflectDistFunction( D, G, F, worldMicroNormal, pixelToCameraNormal, pixelToLightNormal );
	
	// Energy Conservation
	float3 ks = F;
	float3 kd = 1.0f - ks;
	kd *= 1.0f - metallic;	
	float3 diffuse = kd * ( diffuseColor.rgb / PI );
	
	// Light Radiance
	float3 radiance = ( diffuse + specular ) * c_sunColor.rgb * max( dot( worldMicroNormal, pixelToLightNormal ), 0 );
   
	// Ambiance
	float3 ambiance = float3( 0.03f, 0.03f, 0.03f ) * diffuseColor.rgb * ao;
	
	// Final Color
	float4 finalColor = float4( ambiance + radiance, diffuseColor.a );
	
	// HDR Tone Mapping and Gamma Correction
	finalColor.rgb = finalColor.rgb / ( finalColor.rgb + float3( 1.f, 1.f, 1.f ) );
	finalColor.rgb = pow( finalColor.rgb, float3( 1.f / 2.2f, 1.f / 2.2f, 1.f / 2.2f ) );
	
    if( c_debugID == 1 )
    {
        finalColor = albedoTexel;
    }
    else if( c_debugID == 2 )
    {
        finalColor = normalTexel;
    }
    else if( c_debugID == 3 )
    {
        finalColor = metallicTexel;
    }
    else if( c_debugID == 4 )
    {
        finalColor = roughnessTexel;
    }
    else if( c_debugID == 5 )
    {
        finalColor = aoTexel;
    }
    else if( c_debugID == 6 )
    {
        finalColor.rgb = float3( input.uv.x, input.uv.y, 0 );
    }
    else if( c_debugID == 7 )
    {
        finalColor.rgb = EncodeXYZtoRGB( input.worldTangent.xyz );
    }
    else if( c_debugID == 8 )
    {
        finalColor.rgb = EncodeXYZtoRGB( input.worldBitangent.xyz );
    }
    else if( c_debugID == 9 )
    {
        finalColor.rgb = EncodeXYZtoRGB( input.worldNormal.xyz );
    }
    else if( c_debugID == 10 )
    {
        finalColor.rgb = EncodeXYZtoRGB( tbnMicroNormal.xyz );
    }
    else if( c_debugID == 11 )
    {
        finalColor.rgb = diffuse;
    }
    else if( c_debugID == 12 )
    {
        finalColor.rgb = specular;
    }
    else if( c_debugID == 13 )
    {
        finalColor.rgb = D;
    }
    else if( c_debugID == 14 )
    {
        finalColor.rgb = G;
    }
    else if( c_debugID == 15 )
    {
        finalColor.rgb = F;
    }

    return finalColor;
}