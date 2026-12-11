#include "compiler.h"
#include "options.h"
#include "abcio.h"
#include "z80.h"
#include <SDL.h>
#include <SDL_audio.h>

#define div_round(x,y) (((x)+((y)>>1))/(y))

#define RATE			22050		/* Sample rate */
#define NS_PER_SAMPLE		div_round(UINT64_C(1000000000), RATE)

#define VSYNC_RATE		50
#define SAMPLES_PER_VSYNC	div_round(RATE, VSYNC_RATE)
#define SLACK_SAMPLES		(SAMPLES_PER_VSYNC >> 3)

static uint64_t nsample;	/* The next sample to be issued */
static uint64_t nsample_ns;	/* Corresponding ns time */
static uint64_t nsample_ts;	/* Corresponding TSTATE time */
static double   tstate_per_sample;

/*
 * ABC80 sound generation:
 * 
 * SN76477 parameters implemented as:
 *
 * SLF          =   2.9 Hz
 * VCOmin       =   640 Hz
 * VCOmax       =  7811 Hz
 * Noise cutoff = SAMPLE/2 = 11.05 kHz
 * Attack       =    22 ms
 * Decay        =   470 ms
 * Oneshot      =  38.5 ms
 */

#define VCO_MIN 1084
#define VCO_MAX (VCO_MIN+12145)

#define SLF_STEPS_PER_SAMPLE 3

/*
 * The SLF. Returns a value between VCO_MIN and VCO_MAX,
 * and a binary square wave.
 */
struct slf {
    int saw;
    bool sq;
};
static const struct slf *abc80_slf(void)
{
    static struct slf slf = { VCO_MIN, false };
    static int step = SLF_STEPS_PER_SAMPLE;

    slf.saw += step;
    if (slf.saw >= VCO_MAX) {
	step = -SLF_STEPS_PER_SAMPLE;
	slf.sq = true;
    } else if (slf.saw <= VCO_MIN) {
	step = SLF_STEPS_PER_SAMPLE;
	slf.sq = false;
    }
    return &slf;
}

/*
 * The VCO. Returns a count from 0-3 of with an advance
 * frequency = (VCO_SPEED*RATE)/pitch/2
 */
#define VCO_SPEED 768
static int abc80_vco(int pitch)
{
    static int out = 0;		/* 0-3 counter */
    static int acc = 0;		/* Pitch accumulator */

    acc += VCO_SPEED;
    if (acc > pitch) {
	acc -= pitch;
	out = (out + 1) & 3;
    }
    return out;
}

/*
 * Noise - a simple prng
 */
static bool abc80_noise(void)
{
    static uint32_t x;

    x = x * UINT32_C(0x6cfb7f29) + UINT32_C(0x43021ac7);
    return x >> 31;
}

/*
 * Envelope generator
 */
#define ONESHOT div_round(77*RATE, 2000);       /* 38.5 ms */
#define ATTACK  div_round(0x8000*1000, 22*RATE)   /* 22 ms */
#define RELEASE div_round(0x8000*1000, 470*RATE) /* 470 ms */
struct envelope {
    int mag;
    bool en;
};
static const struct envelope *abc80_envelope(int vco, unsigned int ctl)
{
    static struct envelope env;
    static int oneshot = 0;
    bool en;

    if (ctl & 0x100) {
	oneshot = ONESHOT;	/* Trigger oneshot */
    } else if (oneshot > 0) {
	oneshot--;
    }

    /* Envelope select */
    switch ((ctl >> 6) & 3) {
    case 0:
	en = vco & 1;
	break;
    case 1:
	en = true;
	break;
    case 2:
	en = oneshot > 0;
	break;
    case 3:
	en = (vco == 3);
	break;
    }

    env.en = en;

    if (en)
	env.mag = min(0x8000, env.mag + ATTACK);
    else
	env.mag = max(0, env.mag - RELEASE);

    return &env;
}

/*
 * Create one ABC80 sound sample
 */
static int abc80_sound_sample(void)
{
    unsigned int ctl;
    const struct slf *slf;
    const struct envelope *env;
    bool vco, noise, mix;
    int vco_pitch;

    /* Read and clear trigger bit */
    ctl = atomic_fetch_and(&abc80_sound_port, 0xff);

    /* Get mixer input */
    slf = abc80_slf();

    vco_pitch = (ctl & 4) ? slf->saw : (ctl & 2) ? VCO_MAX : VCO_MIN;
    vco = abc80_vco(vco_pitch);

    env = abc80_envelope(vco, ctl);

    noise = abc80_noise();

    /* Mixer */
    vco &= 1;

    switch ((ctl >> 3) & 7) {
    case 0:
	mix = vco;
	break;
    case 2:
	mix = slf->sq;
	break;
    case 1:
	mix = noise;
	break;
    case 3:
	mix = vco & noise;
	break;
    case 4:
	mix = slf->sq & noise;
	break;
    case 6:
	mix = slf->sq & vco & noise;
	break;
    case 5:
	mix = slf->sq & vco;
	break;
    case 7:
	mix = env->en;
	break;
    }
    mix &= (ctl & 1);

    return (mix ? env->mag : 0) - 0x4000;
}

static int abc800_sound_sample(void)
{
    /*
     * XXX: for abc800_sound, keep track of which tstate toggled
     * the audio and generate the waveform
     */
    return 0;
}

static void record_sound_event(uint8_t value)
{
    size_t sample = (TSTATE - nsample_* (ns_per_tstate/RATE);

void abc80_sound_out(uint16_t port, uint8_t value)
{
    (void)port;
    record_sound_event(value);
}

uint8_t abc800_sound_in(uint16_t port)
{
    (void)port;
    record_sound_event(0);
    return 0xff;
}

static SDL_AudioDeviceID sdl_dev;
static SDL_AudioStream sdl_stream;

#define MAX_SAMPLES (SAMPLES_PER_VSYNC + SLACK_SAMPLES)

/* This is called from the vsync timer in CPU context */
static void sound_vsync(uint64_t now_ns, uint64_t delta_ns)
{
    (void)delta_ns;
    
    if (unlikely(!sdl_stream))
	return;
    
    int16_t buf[MAX_SAMPLES];

    if (now_ns > nsample_ns) {
	nsample_ns = now_ns;		/* Audio underrun */
	nsample_ts = TSTATE;
    }

    size_t count = MAX_SAMPLES;

    /* Reduce by excess data already pushed */
    count -= (nsample_ns - now_ns) * RATE / 1000000000;

    if (count > MAX_SAMPLES)
	return;			/* Wraparound -> already enough data */
    
    int16_t *sp = buf;
    if (is_abc800()) {
	for (i = 0; i < count; i++)
	    *sp++ = abc800_sound_sample(nsample++);
    } else {
	for (i = 0; i < count; i++)
	    *sp++ = abc80_sound_sample(nsample++);
    }

    nsample_ns += count * UINT64_C(1000000000) / RATE;
    nsample_ts += TSTATE 

    SDL_PutAudioStreamData(sdl_stream, buf, count << 1);
}

static void sound_close(void)
{
    if (sdl_stream) {
	SDL_UnbindAudioStream(sdl_stream);
	SDL_ClearAudioStream(sdl_stream);
	SDL_DestroyAudioStream(sdl_stream);
    }
    if (sdl_dev) {
	SDL_CloseAudioDevice(sdl_dev);
    }
}

int sound_init(void)
{
    SDL_AudioDeviceID dev;
    SDL_AudioSpec spec = {
	.format   = SDL_AUDIO_S16,
	.channels = 1,
	.freq     = RATE
    };

    sdl_dev = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec);
    if (!sdl_dev)
	goto err;
    
    atexit(sound_close);

    sdl_stream = SDL_CreateAudioStream(NULL, &spec);
    if (!sdl_stream)
	goto err;

    if (!SDL_BindAudioStream(sdl_dev, sdl_stream))
	goto err;

    return 0;
err:
    fprintf(stderr, "%s: could not open audio: %s\n",
	    program_name, SDL_GetError());
    sound_close();
    return -1;
}
