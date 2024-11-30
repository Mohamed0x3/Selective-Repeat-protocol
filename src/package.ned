package network_project;

@license(LGPL);
//
// TODO documentation
//
network Network
{
    submodules:
        nodes[2]: Node {
        	@display("i=device/switch");
        }
        coordinator: Coordinator {
        	@display("i=block/cogwheel");
        }
    connections:
        nodes[0].port <--> nodes[1].port;
        coordinator.node[0] --> nodes[0].coordinator;
        coordinator.node[1] --> nodes[1].coordinator;    
}

