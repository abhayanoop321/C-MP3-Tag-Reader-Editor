/*  Name : Abhay P A
    Project : MP3 Tag Reader and Editor
    Date: 23/11/2025    */
    
#include<stdio.h>
#include<stdlib.h>
#include<string.h>

void help(); // Function to display help message
void view(unsigned char *); // Function to view MP3 tags
unsigned int syncsafe_tosize(unsigned char *); // Converts sync-safe size to integer
int edit(const char *filename, const char *frame_id, const char *new_text); // Edits a specific tag frame
void create_backup(const char *filename); // Creates a backup of the MP3 file

int main(int argc, char *argv[]){
    if(argc<2){ // Check for minimum command-line arguments
        printf("Invalid command line arguments!\n");
        printf("Usage:\n./a.out -x <filename.mp3> \n");
        return 0;
    }
    if(strcmp(argv[1], "-h")==0){ // If help flag is passed
        help();
        return 0;
    }
    if(strcmp(argv[1], "-v")==0){ // View option
        if(argc<3){ // Requires filename
            printf("Invalid command line arguments!\n");
            printf("Usage:\n./a.out -v <filename.mp3> \n");
            return 0;
        }
        view(argv[2]); // Call view function
        return 0;
    }

    if(strcmp(argv[1], "-e")==0){ // Edit option
        if(argc < 5){ // Requires flag, new text, filename
            printf("Usage: ./a.out -e -t \"new title\" file.mp3\n");
            printf("Flags: -t title  -a artist  -A album  -y year  -c content  -m comment\n");
            return 0;
        }

        char *flag = argv[2]; // Extract edit flag
        char *new_text = argv[3]; // New value to update
        char *filename = argv[4]; // Target MP3 filename
        char frame_id[5]; // Stores the correct frame ID

        if(strcmp(flag, "-t")==0) strcpy(frame_id, "TIT2"); // Title
        else if(strcmp(flag, "-a")==0) strcpy(frame_id, "TPE1"); // Artist
        else if(strcmp(flag, "-A")==0) strcpy(frame_id, "TALB"); // Album
        else if(strcmp(flag, "-y")==0) strcpy(frame_id, "TYER"); // Year
        else if(strcmp(flag, "-c")==0) strcpy(frame_id, "TCON"); // Content type
        else if(strcmp(flag, "-m")==0) strcpy(frame_id, "COMM"); // Comment
        else{
            printf("Invalid flag!\n");
            return 0;
        }

        create_backup(filename); // Create backup first

        char backup_name[500]; // Buffer for backup filename
        strcpy(backup_name, filename); // Copy original name
        char *dot = strrchr(backup_name, '.'); // Find last dot
        if(dot) *dot = '\0'; // Remove extension
        strcat(backup_name, "_backup.mp3"); // Add backup suffix

        edit(backup_name, frame_id, new_text); // Perform editing
        return 0;
    }

    printf("Unknown option\n"); // Invalid flag
}

void help(){
    printf("Usage:\n./a.out <filename.mp3> -x\n\n"); // Help info
    printf("Options:\n1. View : -v\n2. Edit: -e\n"); // Display supported operations
}

char *utf16_to_utf8(unsigned char *src, int size){
    int i=0; // Index for input
    if(src[0]==0xFF && src[1]==0XFE){ // Check for UTF-16 BOM
        i=2; // Skip BOM
    }
    char *out=malloc(size+1); // Allocate output buffer
    int j=0; // Output index
    for(; i+1<size; i+=2){ // Convert UTF-16 to UTF-8 (simple extraction)
        out[j++]=src[i];
    }
    out[j]='\0'; // Null terminate
    return out;
}

unsigned int syncsafe_tosize(unsigned char size_bytes[4]){
    return ((size_bytes[0]&0x7F)<<21) | ((size_bytes[1]&0x7F)<<14) | ((size_bytes[2]&0x7F)<<7) | (size_bytes[3]&0x7F); // Convert sync-safe integer
}

void view(unsigned char *file_name){
    FILE *fp=fopen(file_name, "rb"); // Open MP3 file for reading
    if(!fp){
        printf("Error opening mp3 file!\n");
        return;
    }
    unsigned char header[10]; // ID3 header buffer
    if(fread(header, 1, 10, fp)!=10){ // Read ID3 header
        printf("Error reading ID3 header!\n");
        return;
    }
    if(strncmp((char *)header, "ID3", 3)){ // Check for ID3 tag
        printf("ID3 tag not found in %s\n", file_name);
        return;
    }
    if(header[3]!=3){ // Ensure version is ID3v2.3
        printf("Unsupported ID3 version (Supports only V2.3)!\n");
        return;
    }
    unsigned int tag_size=syncsafe_tosize(&header[6]); // Extract tag size
    printf("\nMP3 Tag Information\n");
    printf("Tag size: %d\n", tag_size);
    unsigned int bytes_read=0; // Track bytes read
    while(bytes_read<=tag_size){ // Loop through frames
        unsigned char frame_header[10]; // Frame header
        if(fread(frame_header, 1, 10, fp)!=10){ // Read frame header
            printf("Error reading frame header!\n");
            return;
        }
        if(frame_header[0]==0){ // End of frames
            break;
        }
        char frame_id[5]; // Store frame ID
        memcpy(frame_id, frame_header, 4);
        frame_id[4]='\0';
        unsigned int frame_size=(frame_header[4]<<24 )| (frame_header[5]<<16) | (frame_header[6]<<8) | frame_header[7]; // Extract size
        if(frame_size==0){ // Skip empty frame
            break;
        }
        unsigned char *frame_data=(unsigned char *)malloc(frame_size+1); // Allocate frame data buffer
        if(fread(frame_data, 1, frame_size, fp)!=frame_size){ // Read frame data
            printf("Error reading frame data!\n");
            return;
        }
        frame_data[frame_size]='\0';
        unsigned char encode_byte=frame_data[0]; // Encoding type byte
        char *text;
        if(encode_byte==0X00){ // UTF-8 / ISO-8859-1
            text=(char *)(frame_data+1);
        }
        else if(encode_byte==0x01){ // UTF-16 encoded
            text=utf16_to_utf8(frame_data+1, frame_size-1);
        }
        if(strcmp(frame_id, "TIT2")==0){
            printf("Title: %s\n", text);
        }
        else if(strcmp(frame_id, "TPE1")==0){
            printf("Artist: %s\n", text);
        }
        else if(strcmp(frame_id, "TALB")==0){
            printf("Album: %s\n", text);
        }
        else if(strcmp(frame_id, "TYER")==0){
            printf("Year: %s\n", text);
        }
        else if(strcmp(frame_id, "TCON")==0){
            printf("Content type: %s\n", text);
        }
        else if(strcmp(frame_id, "COMM")==0){
            printf("Comment: %s\n", text);
        }
        free(frame_data); // Free allocated memory
        bytes_read+=10+frame_size; // Move to next frame
    }
    fclose(fp); // Close file
}

void create_backup(const char *filename){
    char backup[500]; // Buffer for backup filename
    strcpy(backup, filename); // Copy original name
    char *dot = strrchr(backup, '.'); // Find extension
    if(dot) *dot = '\0'; // Remove extension
    strcat(backup, "_backup.mp3"); // Add backup suffix

    FILE *src = fopen(filename, "rb"); // Open source file
    FILE *dst = fopen(backup, "wb"); // Open backup for writing

    if(!src || !dst){
        printf("Backup creation failed!\n");
        return;
    }

    int ch;
    while((ch = fgetc(src)) != EOF) // Copy byte-by-byte
        fputc(ch, dst);

    fclose(src);
    fclose(dst);

    printf("Backup created: %s\n", backup); // Notify user
}

int edit(const char *filename, const char *frame_id, const char *new_text){
    FILE *fp = fopen(filename, "rb"); // Open backup file
    if(!fp){
        printf("Cannot open backup file!\n");
        return 0;
    }

    fseek(fp, 0, SEEK_END); // Move to end
    long size = ftell(fp); // File size
    fseek(fp, 0, SEEK_SET); // Rewind

    unsigned char *buf = malloc(size); // Allocate buffer for entire file
    fread(buf, 1, size, fp); // Read file into memory
    fclose(fp);

    unsigned int tag_size = syncsafe_tosize(&buf[6]); // Extract tag size

    unsigned int pos = 10; // Start after header
    int found = 0; // Track if frame exists

    while(pos + 10 < tag_size){ // Loop through frames
        if(buf[pos] == 0) break;

        if(memcmp(&buf[pos], frame_id, 4) == 0){ // Match frame
            found = 1;
            break;
        }

        unsigned int fsize =
            (buf[pos+4]<<24)|(buf[pos+5]<<16)|(buf[pos+6]<<8)|buf[pos+7]; // Size of current frame

        pos += 10 + fsize; // Move to next frame
    }

    if(!found){ // Frame not present
        printf("Frame not found!\n");
        free(buf);
        return 0;
    }

    unsigned int old_size =
        (buf[pos+4]<<24)|(buf[pos+5]<<16)|(buf[pos+6]<<8)|buf[pos+7]; // Old frame size

    unsigned int new_size = strlen(new_text) + 1; // New frame size (+ encoding byte)
    int diff = new_size - old_size; // Difference in size

    unsigned char *newbuf = malloc(size + diff); // Allocate new buffer

    memcpy(newbuf, buf, pos); // Copy data before frame

    memcpy(newbuf + pos, frame_id, 4); // Copy frame ID

    newbuf[pos+4] = (new_size >> 24) & 0xFF; // Update frame size bytes
    newbuf[pos+5] = (new_size >> 16) & 0xFF;
    newbuf[pos+6] = (new_size >> 8) & 0xFF;
    newbuf[pos+7] = new_size & 0xFF;

    newbuf[pos+8] = 0x00; // Flags byte 1
    newbuf[pos+9] = 0x00; // Flags byte 2

    newbuf[pos+10] = 0x00;  // Encode as UTF-8

    memcpy(newbuf + pos + 11, new_text, strlen(new_text)); // Copy new text

    unsigned int after_old = pos + 10 + old_size; // Position after old frame data
    unsigned int after_new = pos + 11 + strlen(new_text); // Position after new frame data

    memcpy(newbuf + after_new, buf + after_old, size - after_old); // Copy rest of original file

    fp = fopen(filename, "wb"); // Write updated buffer to file
    fwrite(newbuf, 1, size + diff, fp);
    fclose(fp);

    printf("Edit successful: %s updated\n", frame_id); // Notify user

    free(buf);
    free(newbuf);
    return 1; // Done
}
