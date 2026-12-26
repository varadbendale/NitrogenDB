starting with the io stuff reading and writing in the disk those stuff suppose if any of the page is required we directly use it from them now there is also one thing which is like any of them is used then like we always track if the code is going in the io or not for the mutex purposes

now there can be the thing multiple of the people or users accessing the thing so it is quite important that we put the lock on each of the frame which we are using or not

the backbone function of this thing is like getting which of the frame in the thing is free so we can take that one and put the page in the frame so pretty much we have like if any of the frame is deleted we can just assign that page in the frame so we have the bitmaps for checking each one of it the similar way which was used in the fsm if it is dead we pick else we just move for the next one now see if none of the frame is dead we need to like remove one of the frame which is like no one is using that reposnsibilty is given to the clock algorithm so pretty much we have two of the options if the thing is for force we just get it directly else we wait till the optimimal condition is not met
pretty much like in we call the clock function in like the time spaces now ofc each one of it contains the mutex locks for the thing

now from the clock algorithm here it is pretty much like we track two things like the use counts how many of the thread are using the same frame so pretty much like if the use count is 0 it is quite the thing like we can remove the thing now see even in the thing we also have the counter which is like clock counter like how many of the times are these frames are under the review for getting the thing free and as soon as we get the thing is like used up more that clock counter would be bit bigger and whatever those counter would be bigger means it is like used up more and more so pretty and like whichever is smaller we pick and treat on that one now if the type is force we give directly the smaller one or else we just update up all clock counter decremented it up by one and move on if any of it is zero in that one we return the thing else just we need to wait simple as that now also if any of them is found we like update up all the stats and then like move also if any of the frame is dirty or updated we first need to update the thing up in the file and then  move to the next one now here as well we put the thing in the mutex lock first also the the thing which says like the frame is dead or not we have a valid bit as well if the bit is valid only then we can treat else it is already dead we can use it directly

background_dirty_writer this is like in a interval of the time we just keep on updating the all the dirty pages and write it up in the file so that like we it can be quite faster like a optimization it is

few of the normal functions now if delete the page then like we get the inputs put it in the lock and then just change the parameters of the thing and then like we do it now also we just write whatever is deleted in the thing 0 in the whole page so yeah we can update it up

insert_page_in_frame we get the page id and then like just get the page from the file or the cache or whatever it is and then like we put the thing in the frame same thing put it in the frame whichever we get from the clock simple 

similarly insert_the_thing this same thing just the frame is updated as per the page num and we need to update the thing in the file sa per written in the frame simple 

not_in_use_get_out basically we just make the frame dead like put all the parameters to be dead and then like when the clock does its work it removes it or can be used on 

now few of the features here like some stats are udpated as we do stuff for understanding how better our buffer is working like 
hits  the page asked is present in the frame already 
misses   if the page is not in the frame 
clock     how many times the clock is been used up 
evictions     we dont find the dead frame so need to like remove one the thing which is like not in use or clock gives 
flushes  if the thing is dirty we need to flush the whole thing write it in the file again liek that 


also some of the advance features like for example we are asking for a particular page we need to like suppose we need to go and pick the pages which are not as well so we kind of tend to use the os alg which like already readies up which of the pages could be called and then like keeps it ready in the cache so when we call the read from file it just picks from the cache and take use it well implementation of ti is wstill pending so yeah 