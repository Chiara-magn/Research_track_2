#include <memory>
#include "rclcpp/rclcpp.hpp"
#include "robot_action_server/action/move_x.hpp"
#include "rclcpp_action/rclcpp_action.hpp"

class MoveActionServer : public rclcpp::Node {
public:
    using MoveX = robot_action_server::action::MoveX;
    using GoalHandleMoveX = rclcpp_action::ServerGoalHandle<MoveX>;
    rclcpp_action::Server<MoveX>::SharedPtr action_server_;

    rclcpp_action::GoalResponse handle_goal(
        const rclcpp_action::GoalUUID & uuid,
        std::shared_ptr<const MoveX::Goal> goal)
    {
        (void)uuid; // evito warning variabile non usata
        (void)goal; // evito warning goal non usato
        return rclcpp_action::GoalResponse::ACCEPT_AND_EXECUTE;
    }

    rclcpp_action::CancelResponse handle_cancel(
        std::shared_ptr<GoalHandleMoveX> goal_handle) // goal in esecuzione
    {
        (void)goal_handle; // evito warning variabile non utilizzata
        return rclcpp_action::CancelResponse::ACCEPT; // accetto la richiesta di cancellazione 
    }

    void handle_accepted(
        std::shared_ptr<GoalHandleMoveX> goal_handle
    ){
        std::thread{std::bind(&MoveActionServer::execute, this, goal_handle)}.detach();

    }

    MoveActionServer() : Node("move_action_server")
    {
        action_server_ = rclcpp_action::create_server<MoveX>(
            this,
            "move_x",
            std::bind(&MoveActionServer::handle_goal, this, std::placeholders::_1, std::placeholders::_2),
            std::bind(&MoveActionServer::handle_cancel, this, std::placeholders::_1),
            std::bind(&MoveActionServer::handle_accepted, this, std::placeholders::_1)
        );
    }

    private:
    void execute(const std::shared_ptr<GoalHandleMoveX> goal_handle);

};

// funzione di esecuzione
void MoveActionServer::execute(const std::shared_ptr<GoalHandleMoveX> goal_handle)
{ 
    const auto goal = goal_handle->get_goal(); // prendo il goal senza modificarlo
    int target = goal->distance;  // esempio: distanza da percorrere
    auto feedback = std::make_shared<MoveX::Feedback>();
    auto result = std::make_shared<MoveX::Result>();

    //loop di esecuzione
    for(int i = 0; i <= target; i++){
        if (goal_handle ->is_canceling()){
            result->final_position = i; //salva la posizione raggiunta come risultato parziale
            goal_handle->canceled(result); // comunico a ROS2 che il goal è stato cancellato 
            RCLCPP_INFO(this->get_logger(), "Goal cancellato"); // scrive il messaggio del goal cancellato
            return;
        }
        feedback->current_position = i; // setta la posizione corrente
        goal_handle->publish_feedback(feedback); //pubblica il feesback
        RCLCPP_INFO(this->get_logger(), "Feedback: posizione %d", i); // stampa nel log

        rclcpp::sleep_for(std::chrono::milliseconds(500)); // aspettiamo per vedere i feedback

    }
    
    result->final_position = target; // imposta posizione finale raggiunta
    goal_handle->succeed(result); //goal riuscito con successo
    RCLCPP_INFO(this->get_logger(), "Goal completato con successo"); //scrive nel log  

}

int main(int argc, char **argv){
    rclcpp::init(argc, argv);
    auto node = std::make_shared<MoveActionServer>();
    rclcpp::spin(node);
    rclcpp::shutdown();
}