#pragma once

// Pigment stays in the atlas. These small features are lit independently
// on the moving skin. Fade individual scales and rays before they alias.
constexpr auto fishDetail=R"glsl(
float scales(vec2 st, float amount, vec3 back, vec3 across, inout vec3 n, inout vec3 tint) {
    st.x+=.16*sin(.79*st.y)+.039*cos(st.x*2.3+st.y);
    float fade=amount*(1.-smoothstep(.32,.86,max(fwidth(st.x),fwidth(st.y))));
    // Two interleaved rows of overlapping, round-edged scales.
    vec2 a=fract(st)-.5, b=fract(st+.5)-.5;
    vec2 d=dot(a,a)<dot(b,b)?a:b;
    float r=dot(d,d)*4.;
    float exposed=smoothstep(-.30,.24,d.x);
    float seam=smoothstep(.32,.59,r)*(.46+.54*exposed);
    float pearl=fract(dot(floor(2.*(st-d)+.5),vec2(.369,.723)));
    float lip=smoothstep(.08,.28,d.x)*(1.-smoothstep(.0,.19,abs(r-.37)));
    vec2 slope=d*(.36-.45*smoothstep(.27,.51,r))+.25*lip*vec2(1.,d.y);
    n=normalize(n+fade*(back*slope.x+across*slope.y));
    tint*=1.+fade*(.036+.095*(pearl-.5)-.22*seam+.14*lip);
    return fade*lip*(.29+1.12*smoothstep(.77,.99,pearl));
}
// Each ray forks at a slightly different distance from the root.
float finRay(float cycle,float span) {
    float pixelWidth=fwidth(cycle);
    cycle+=.09*sin(3.81*cycle+span)+.045*sin(1.47*cycle-4.*span);
    float seed=fract(floor(cycle)*.618);
    float fork=smoothstep(.28+.29*seed,.91,span);
    float d=abs(abs(fract(cycle)-.5)-fork*(.18+.09*seed));
    float rib=1.-smoothstep(.012,.092-.035*fork+.38*pixelWidth,d);
    return rib*(1.-smoothstep(.14,.48,pixelWidth))*(.64+.36*seed)
            *smoothstep(.05,.31,span)*(1.-.66*smoothstep(.74,1.,span));
}
vec3 cornea(vec2 q,vec3 iris,float gloss,bool overhead) {
    float r=length(q),angle=atan(q.y,q.x+.00001);
    float fibre=.065*cos(angle*56.+r*6.)+.042*cos(angle*39.-r*2.);
    vec3 ring=iris*(.64+fibre-.23*q.y+.34*smoothstep(.65,.81,r));
    vec3 pupil=vec3(.003,.006,.011)+vec3(.012,.014,.016)*r*r;
    vec3 c=mix(pupil,ring,smoothstep(.52,.58,r)*(1.-smoothstep(.81,.91,r)));
    float catchlight=pow(gloss,266.);
    if(overhead) catchlight=1.-smoothstep(.04,.22,length(q-vec2(-.17,-.40)));
    c+=vec3(.14,.20,.27)*smoothstep(.46,.70,r)*pow(gloss,12.);
    return c+vec3(.94,.98,1.)*catchlight;
}
)glsl";
