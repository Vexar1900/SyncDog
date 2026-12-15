# SyncDog
File-Synchronization software, made by a student.

Syncdog is a program that uses:
- C as it's main language
- Sockets
- TCP
- File Transfer
- File Synchronization
- Crossplatform (linux and windows)
## Syncdog is under development
File Synchronization is still being worked on but it's capable to send files to another device as long as your device is compatible and on a local network.

There is plenty of issues with the program:

1.Certain file names can't be correctly interpreted on windows, resulting on a error on a windows machine because file transfer with unicode names have windows compatibility issues as of now and some files can't be correctly created

2.Synchronization still don't exist, library will send files and target will place them on SyncDogReceived, if there is already files inside SyncDogReceived then:

-New files with different names inside SyncDogReceived won't be overwritten

-New files with the same name inside SyncDogReceived will be overwritten

3.Directories can't be read or sent by library neither can target accept them, only files are accepted

4.Files sent by library only contain the correspondent file name, no creation date, access rights, etc

5.All testes were run on a linux machine using wine, it means that the program might not work on your windows machine and somethings like windows firewall and windows filepaths weren't tested

6.The file transfer between devices with 32 and 64 bits are not supported, both programs should use compatible arquitectures

7.If the files are stored on library and then tempered with before sending them to target, there could be a partial send or the program could fail

8.The server can only have one target per send

# WARNING
**NOT SAFE TO USE FOR UNTRUSTED ENVIRONMENTS**

**-There is no authenticated handshake**

**-There is no encryption**

**-There is no protection against Path Traversal**

**-There is no file integrity check**

**EVEN ON YOUR LOCAL NETWORK USE AT YOUR OWN RISK**

But if you want to use it, make sure that:
- Before using it you have a backup of your files
- You are not using it to transfer files that main contain sensitive data
- You are connecting to a safe device you trust
- You are not using it on unsafe devices
- You understand that a successful transfer don't guarantees file integrity

Releases:

[SyncDog v0.2.0-alpha](https://github.com/Vexar1900/SyncDog/releases/tag/Alpha)

[SyncDog v0.1.0-alpha](https://github.com/Vexar1900/SyncDog/releases/tag/Test)

### How to use:
Both programs should be able to communicate using IPv4 on port 50600 as long as they are on local network.

Both linux and windows should be able to communicate.

To run the server(library) to send files to target you need:

- Run SyncDogLibrary.exe if you are on windows, or Run SyncDogLibrary if you are on linux using the terminal
then
- Select 1 and place the directory path like "/mnt/hdd/Musics" per example without the quotation marks
- Wait for the program to finish and then type anything and press enter to continue
- Select 2 and wait for target to connect

To run the client(target) to get the files from the server you need:

- Run SyncDogTarget.exe if you are on windows, or Run SyncDogTarget if you are on linux using the terminal
then
- Put in the server's ip address and press enter
- Then Library will send the files stored by Library and Target will receive then and store them on SyncDogReceived

Note:If you don't known the server's ip address
On linux:
- Open the terminal and type "ip addr"
- Look for something like "192.168.x.x" or "10.x.x.x" that is your local address on your local network
On windows:
- Open the command prompt and type "ipconfig"
- Look for something like "192.168.x.x" or "10.x.x.x" that is your local address on your local network

Note:To compile the programs yourself you need the fs_compat.h and net_compat.h files
