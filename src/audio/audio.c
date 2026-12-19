#include "audio.h"
#include "../game/player.h"
#include "../game/game.h"
#include "../level/map.h"
#include "../game/game.h"
#include "../input/input.h"

#include <math.h>
#include <string.h>
#include <stdlib.h>

ALCdevice *audioDevice = NULL;
ALCcontext *audioContext = NULL;

//door audio
ALuint openDoorBuffer;
ALuint openDoorSource[DOOR_SOURCE_MAX];
//pickup audio
ALuint pickupBuffer[PICKUP_SOURCE_MAX];
ALuint pickupSource[PICKUP_SOURCE_MAX];
//bg music
ALuint bgMusic_1_Buffer;
ALuint bgMusic_1_Source;
// steps sound
ALuint footstepBuffer;
ALuint footstepSource[MAX_PLAYERS];

//player die sound
ALuint diedBuffer;
ALuint diedSource;
ALuint hurtBuffer;
ALuint hurtSource;

// win sound
ALuint winBuffer;
ALuint winSource;


// enemy killed sound
ALuint enemyDeathBuffer[ENEMY_SOURCE_MAX];
ALuint enemyDeathSource[ENEMY_SOURCE_MAX];
//enemy sound
ALuint enemySoundBuffer[ENEMY_SOURCE_MAX];
ALuint enemySoundSource[ENEMY_SOURCE_MAX];

//weapon sound
ALuint weaponSoundBuffer[WEAPON_SOURCE_MAX];
ALuint weaponSoundSource[WEAPON_SOURCE_MAX];

float footstepTimer[MAX_PLAYERS];

static float randomFloat(float min, float max){
    return min + ((float)rand() / RAND_MAX) * (max - min);
}

/* Puts a sound source at x, y (in tiles, like every position in here).
 * There is only one listener and it sits on player 1. With one player the
 * source simply goes where the sound is. In co-op the sound belongs to
 * whoever is closest to it: it is placed so it comes from the direction
 * and distance that player would hear it from. */
static void setSourcePosition(ALuint source, float x, float y){
    const Player *l = &player[0];                                 // the listener
    const Player *n = nearest_player(x * 64.0f, y * 64.0f);       // who hears it

    if (n != l){
        float ox = x - n->px / 64.0f, oy = y - n->py / 64.0f;     // offset from the hearer
        float na = degToRad(n->pa), la = degToRad(l->pa);

        //split it into in front of / to the right of the hearer
        float front = ox *  cos(na) - oy * sin(na);
        float right = ox *  sin(na) + oy * cos(na);

        //and rebuild the same offset around the listener
        x = l->px / 64.0f + front * cos(la) + right * sin(la);
        y = l->py / 64.0f - front * sin(la) + right * cos(la);
    }

    alSource3f(source, AL_POSITION, x, y, 0.0f);
}



int enemyCanSeePlayer(int x)
{
    float enemyX = sp[x].x;
    float enemyY = sp[x].y;

    const Player *p = nearest_player(enemyX, enemyY);
    float dx = p->px - enemyX;
    float dy = p->py - enemyY;

    float distance = sqrt(dx * dx + dy * dy);

    // How far the enemy can see
    if (distance > 400.0f)
        return 0;

    // Number of points we check between enemy and player
    int steps = (int)(distance / 4.0f);

    for (int i = 1; i < steps; i++)
    {
        float checkX = enemyX + dx * ((float)i / steps);
        float checkY = enemyY + dy * ((float)i / steps);

        int mapXPos = (int)checkX / 64;
        int mapYPos = (int)checkY / 64;

        // Wall blocks the enemy's view
        if (map.walls[mapYPos * map.width + mapXPos] != 0)
        {
            return 0;
        }
    }

    return 1;
}


//AUDIO
void load_audio(){
    loadEnemySounds();
    loadPickupSounds();
    loadDoorSounds();
    loadWeaponSounds();
}

void enemyDeadSound(int x){
    
    setSourcePosition(
        enemyDeathSource[x],
        sp[x].x / 64.0f,
        sp[x].y / 64.0f
    );
    // add some variation
    alSourcef(enemyDeathSource[x], AL_PITCH, randomFloat(0.92f, 1.08f));

    alSourcef(enemyDeathSource[x], AL_GAIN, randomFloat(4.65f, 5.85f));

    alSourceRewind(enemyDeathSource[x]);
    alSourcePlay(enemyDeathSource[x]);

}

/* Plays when an enemy lands a hit on the player. It deliberately uses the
 * same clip as the bullet-hits-enemy sound for now; to change it, point
 * hurtBuffer at a different file in audioInit(). Non-positional, because
 * it happens to the listener rather than somewhere in the map. */
void playerHurtSound(void){
    alSourcef(hurtSource, AL_PITCH, randomFloat(0.92f, 1.08f));
    alSourceRewind(hurtSource);
    alSourcePlay(hurtSource);
}

void updateEnemySound(int x)
{
    if(sp[x].state == 1){
        setSourcePosition(
        enemySoundSource[x],
        sp[x].x / 64.0f,
        sp[x].y / 64.0f
        );
        const Player *p = nearest_player(sp[x].x, sp[x].y);
        float dx = fabs(p->px - sp[x].x);
        float dy = fabs(p->py - sp[x].y);
        float dist_sqr = dx * dx + dy * dy;
        if (gameState == STATE_PLAY  && dist_sqr <= (5*mapS) * (5*mapS) ){
            ALint state;
            alGetSourcei(enemySoundSource[x], AL_SOURCE_STATE, &state);

            if (state != AL_PLAYING){
                alSourcePlay(enemySoundSource[x]);
            }
        }else{
            alSourcePause(enemySoundSource[x]);
        } 
    }else{
        alSourceStop(enemySoundSource[x]);
    }     

}


void updateFootsteps(float delta_time)
{
    for (int i = 0; i < numPlayers; i++)
    {
        if (!player_walking(&player[i])) {
            footstepTimer[i] = 0.0f;
            continue;
        }

        footstepTimer[i] -= delta_time;

        if(footstepTimer[i] <= 0){
            // add some variation
            alSourcef(footstepSource[i], AL_PITCH, randomFloat(0.92f, 1.08f));

            alSourcef(footstepSource[i], AL_GAIN, randomFloat(0.65f, 0.85f));

            alSourceRewind(footstepSource[i]);
            alSourcePlay(footstepSource[i]);

            footstepTimer[i] = randomFloat(0.5f - player[i].speed, 0.57f - player[i].speed);
            // footstepTimer = randomFloat(0.32f, 0.44f);

        }
    }
}



void updateListener()
{
    // Player position (player 1, see setSourcePosition for how player 2 hears)
    alListener3f(
        AL_POSITION,
        player[0].px / 64.0f,
        player[0].py / 64.0f,
        0.0f
    );

    // Convert player's angle to radians
    float angle = degToRad(player[0].pa);

    // OpenAL listener orientation
    float orientation[] = {
        -cos(angle), sin(angle), 0.0f,   // forward
        0.0f,        0.0f,       1.0f    // up
    };

    alListenerfv(AL_ORIENTATION, orientation);
}



void updatePickupSound(int key_id)
{
    ALint state;
    for (int i = 0; i < PICKUP_SOURCE_MAX; i++)
    {
        alGetSourcei(pickupSource[i], AL_SOURCE_STATE, &state);
        if (state != AL_PLAYING)
        {
            setSourcePosition(
                pickupSource[i],   
                sp[key_id].x / 64.0f,
                sp[key_id].y / 64.0f
            );

            alSourcePlay(pickupSource[i]);
            return;
        }
        
    }
    
}


void updateDoorSound(float doorX, float doorY)
{
    ALint state;
    for (int i = 0; i < DOOR_SOURCE_MAX; i++)
    {
        alGetSourcei(openDoorSource[i], AL_SOURCE_STATE, &state);
        if (state != AL_PLAYING)
        {
            setSourcePosition(
                openDoorSource[i],   
                doorX,
                doorY
            );

            alSourcef(openDoorSource[i], AL_PITCH, randomFloat(0.9f, 1.1f));
            alSourcef(openDoorSource[i], AL_GAIN, randomFloat(0.85f, 1.35f));

            alSourceRewind(openDoorSource[i]);
            alSourcePlay(openDoorSource[i]);
            return;
        }
        
    }
    
}





void updateMusic()
{
    if (gameState == STATE_PLAY){
        ALint state;
        alGetSourcei(bgMusic_1_Source, AL_SOURCE_STATE, &state);

        if (state != AL_PLAYING){
            alSourcePlay(bgMusic_1_Source);
        }
    }
    else{
        alSourceStop(bgMusic_1_Source);
    }
}


int loadWav(const char *filename, ALuint *buffer)
{
    FILE *file = fopen(filename, "rb");

    if (file == NULL)
    {
        printf("Could not open WAV file: %s\n", filename);
        return 0;
    }

    char riff[4];
    char wave[4];
    int chunkSize;

    fread(riff, 1, 4, file);
    fread(&chunkSize, 4, 1, file);
    fread(wave, 1, 4, file);

    if (strncmp(riff, "RIFF", 4) != 0 ||
        strncmp(wave, "WAVE", 4) != 0)
    {
        printf("%s is not a WAV file!\n", filename);
        fclose(file);
        return 0;
    }

    short audioFormat;
    short channels;
    int sampleRate;
    short bitsPerSample;

    char fmt[4];
    int fmtSize;

    fread(fmt, 1, 4, file);
    fread(&fmtSize, 4, 1, file);

    fread(&audioFormat, 2, 1, file);
    fread(&channels, 2, 1, file);
    fread(&sampleRate, 4, 1, file);

    fseek(file, 6, SEEK_CUR);

    fread(&bitsPerSample, 2, 1, file);

    printf("WAV: %s\n", filename);
    printf("Format: %d\n", audioFormat);
    printf("Channels: %d\n", channels);
    printf("Sample rate: %d\n", sampleRate);
    printf("Bits per sample: %d\n", bitsPerSample);


    
     // Find the "data" chunk
    char chunkID[4];
    int dataSize;

    while (1)
    {
        if (fread(chunkID, 1, 4, file) != 4)
        {
            printf("Could not find WAV data chunk!\n");
            fclose(file);
            return 0;
        }

        fread(&dataSize, 4, 1, file);

        if (strncmp(chunkID, "data", 4) == 0)
        {
            break;
        }

        
         // skip to data chunk
        fseek(file, dataSize, SEEK_CUR);
    }

    printf("Audio data size: %d bytes\n", dataSize);


    
     // Allocate memory for the audio samples
    unsigned char *data = malloc(dataSize);

    if (data == NULL)
    {
        printf("Could not allocate memory for audio!\n");
        fclose(file);
        return 0;
    }


    fread(data, 1, dataSize, file);
    fclose(file);
    
    // Create an OpenAL buffer
    alGenBuffers(1, buffer);
    
    // Tell OpenAL what kind of audio we loaded
    ALenum format;

    if (channels == 1 && bitsPerSample == 16)
    {
        format = AL_FORMAT_MONO16;
    }
    else if (channels == 2 && bitsPerSample == 16)
    {
        format = AL_FORMAT_STEREO16;
    }
    else
    {
        printf("Unsupported WAV format!\n");
        free(data);
        return 0;
    }
    // Put the audio data into the OpenAL buffer
    alBufferData(
        *buffer,
        format,
        data,
        dataSize,
        sampleRate
    );

    free(data);
    return 1;

}


void loadWeaponSounds()
{
    for (int i = 0; i < WEAPON_SOURCE_MAX; i++)
    {
        if (!loadWav("assets/audio/shoot.wav",&weaponSoundBuffer[i])){
            printf("Failed to load enemy %d sound!\n", i);
            continue;
        }

        printf("Enemy %d sound loaded!\n", i);
        alGenSources(1, &weaponSoundSource[i]);
        alSourcei(weaponSoundSource[i],AL_BUFFER,weaponSoundBuffer[i]);
        alSourcei(weaponSoundSource[i], AL_LOOPING, AL_FALSE);

        // positional audio
        alSourcei(weaponSoundSource[i],AL_SOURCE_RELATIVE,AL_TRUE);
        alSourcef(weaponSoundSource[i], AL_GAIN, 0.5f);

    }

      


    
}




void loadEnemySounds()
{
    for (int i = 0; i < numSprite; i++)
    {
        if (sp[i].type != 3)
            continue;
        
        int sound_num = (rand() % 3) + 1;
        char filename[64];
        sprintf(filename, "assets/audio/enm%d.wav", sound_num);

        if (!loadWav(filename,&enemySoundBuffer[i])){
            printf("Failed to load enemy %d sound!\n", i);
            continue;
        }

        printf("Enemy %d sound loaded!\n", i);
        alGenSources(1, &enemySoundSource[i]);
        alSourcei(enemySoundSource[i],AL_BUFFER,enemySoundBuffer[i]);
        alSourcef(enemySoundSource[i], AL_GAIN, 0.5f);
        alSourcei(enemySoundSource[i], AL_LOOPING, AL_TRUE);

        // positional audio
        alSourcei(enemySoundSource[i],AL_SOURCE_RELATIVE,AL_FALSE);
        alSourcef(enemySoundSource[i],AL_REFERENCE_DISTANCE,1.0f);
        alSourcef(enemySoundSource[i],AL_ROLLOFF_FACTOR,3.0f);
        alSourcef(enemySoundSource[i], AL_MAX_DISTANCE, 7.0f);



          //load enemy death audio
        if (!loadWav("assets/audio/swipe1.wav", &enemyDeathBuffer[i])){
            printf("Failed to load enemydeath sound!\n");
        }
        else{
            printf("Enemydeath sound loaded!\n");
            alGenSources(1, &enemyDeathSource[i]);
            alSourcei(enemyDeathSource[i], AL_BUFFER, enemyDeathBuffer[i]);
            alSourcef(enemyDeathSource[i], AL_GAIN, 5.0f);
            alSourcei(enemyDeathSource[i], AL_LOOPING, AL_FALSE);

            alSourcei(enemyDeathSource[i],AL_SOURCE_RELATIVE,AL_FALSE);
            alSourcef(enemyDeathSource[i],AL_REFERENCE_DISTANCE,1.0f);
            alSourcef(enemyDeathSource[i],AL_ROLLOFF_FACTOR,3.0f);
            alSourcef(enemyDeathSource[i], AL_MAX_DISTANCE, 7.0f);

        }
    }

      


    
}



void loadPickupSounds()
{
    for (int i = 0; i < PICKUP_SOURCE_MAX; i++)
    {

        //load pickup audio
        if (!loadWav("assets/audio/pickup.wav", &pickupBuffer[i])){
            printf("Failed to load pickup sound!\n");
        }
        else{
            printf("Pickup sound loaded!\n");
            alGenSources(1, &pickupSource[i]);
            alSourcei(pickupSource[i], AL_BUFFER, pickupBuffer[i]);
            alSourcef(pickupSource[i], AL_GAIN, 1.0f);

        }
    }
}

void loadDoorSounds(){
    //load door audio
    if (!loadWav("assets/audio/open_door_2.wav", &openDoorBuffer)){
        printf("Failed to load door sound!\n");
        return;
    }

    printf("Door sound loaded!\n");

    for (int i = 0; i < DOOR_SOURCE_MAX; i++)
    {
        alGenSources(1, &openDoorSource[i]);
        alSourcei(openDoorSource[i], AL_BUFFER, openDoorBuffer);
        alSourcef(openDoorSource[i], AL_GAIN, 1.0f);

        alSourcei(openDoorSource[i], AL_SOURCE_RELATIVE, AL_FALSE);
        alSourcef(openDoorSource[i], AL_REFERENCE_DISTANCE, 1.0f);
        alSourcef(openDoorSource[i], AL_ROLLOFF_FACTOR, 1.0f);
    }
    
}

void audioInit()
{

    alDistanceModel(AL_INVERSE_DISTANCE_CLAMPED);


    audioDevice = alcOpenDevice(NULL);

    if (audioDevice == NULL){
        printf("Failed to open audio device!\n");
        return;
    }

    audioContext = alcCreateContext(audioDevice, NULL);

    if (audioContext == NULL)
    {
        printf("Failed to create OpenAL context!\n");
        alcCloseDevice(audioDevice);
        audioDevice = NULL;
        return;
    }

    alcMakeContextCurrent(audioContext);
    printf("OpenAL audio initialized!\n");


    //load bg music
    // if (!loadWav("assets/audio/Maze3DSong.wav", &bgMusic_1_Buffer)){ //
    //     printf("Failed to load background music!\n");
    // }
    // else{
    //     printf("Background music loaded!\n");
    //     alGenSources(1, &bgMusic_1_Source);
    //     alSourcei(bgMusic_1_Source, AL_BUFFER, bgMusic_1_Buffer);
    //     alSourcei(bgMusic_1_Source, AL_SOURCE_RELATIVE, AL_TRUE);
    //     alSourcei(bgMusic_1_Source, AL_LOOPING, AL_TRUE);
    //     alSourcef(bgMusic_1_Source, AL_GAIN, 0.5f);
    // }

     //load walk audio
    if (!loadWav("assets/audio/walk1.wav", &footstepBuffer)){ //
        printf("Failed to load steps sound!\n");
    }
    else{
        printf("steps sound loaded!\n");
        alGenSources(MAX_PLAYERS, footstepSource);
        for (int i = 0; i < MAX_PLAYERS; i++)
        {
            alSourcei(footstepSource[i], AL_BUFFER, footstepBuffer);
            alSourcei(footstepSource[i], AL_LOOPING, AL_FALSE);

            alSourcei(footstepSource[i], AL_SOURCE_RELATIVE, AL_TRUE);
            alSourcef(footstepSource[i], AL_GAIN, 1.0f);
        }
    }

    //load die audio
    if (!loadWav("assets/audio/die.wav", &diedBuffer)){
        printf("Failed to load died sound!\n");
    }
    else{
        printf("died sound loaded!\n");
        alGenSources(1, &diedSource);
        alSourcei(diedSource, AL_BUFFER, diedBuffer);
        alSourcei(diedSource, AL_SOURCE_RELATIVE, AL_TRUE);
        alSourcef(diedSource, AL_GAIN, 1.0f);

    }

    //load player hurt audio - same clip as the enemy hit for now,
    //swap this filename when you have a dedicated one
    if (!loadWav("assets/audio/swipe1.wav", &hurtBuffer)){
        printf("Failed to load hurt sound!\n");
    }
    else{
        printf("hurt sound loaded!\n");
        alGenSources(1, &hurtSource);
        alSourcei(hurtSource, AL_BUFFER, hurtBuffer);
        alSourcei(hurtSource, AL_SOURCE_RELATIVE, AL_TRUE);
        alSourcei(hurtSource, AL_LOOPING, AL_FALSE);
        alSourcef(hurtSource, AL_GAIN, 1.0f);
    }

    //load win audio
    if (!loadWav("assets/audio/win.wav", &winBuffer)){
        printf("Failed to load win sound!\n");
    }
    else{
        printf("win sound loaded!\n");
        alGenSources(1, &winSource);
        alSourcei(winSource, AL_BUFFER, winBuffer);
        alSourcei(winSource, AL_SOURCE_RELATIVE, AL_TRUE);
        alSourcef(winSource, AL_GAIN, 0.5f);

    }

}
