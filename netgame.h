#ifndef NETGAME_H_
#define NETGAME_H_

// Plays a two-player game over the network. The host is Player A and plays first, the guest is Player B.
// Returns EXIT_SUCCESS if the game ended normally, EXIT_FAILURE if the connection failed or a player left.
int playNetworkGame(int isHost); //which controls the entire online game

#endif  // NETGAME_H_
