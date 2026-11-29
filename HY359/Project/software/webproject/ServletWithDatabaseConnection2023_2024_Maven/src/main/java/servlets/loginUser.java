package servlets;

import database.tables.EditPetKeepersTable;
import database.tables.EditPetOwnersTable;
import jakarta.servlet.ServletException;
import jakarta.servlet.http.*;
import mainClasses.PetKeeper;
import mainClasses.PetOwner;

import java.io.IOException;
import java.io.PrintWriter;
import java.sql.SQLException;

public class loginUser extends HttpServlet {
    @Override
    protected void doGet(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {
        HttpSession session=request.getSession();
        if(session.getAttribute("loggedIn")!=null) {
            response.setStatus(200);
            EditPetKeepersTable keepersTable = new EditPetKeepersTable();
            EditPetOwnersTable ownersTable = new EditPetOwnersTable();
            PetKeeper petkeeper=null;
            PetOwner petowner=null;
            try {
                petkeeper = keepersTable.getPetKeeperByUsername(session.getAttribute("loggedIn").toString());
                if(petkeeper!=null){
                    response.getWriter().write(keepersTable.databasePetKeeperToJSON(petkeeper.getUsername(),petkeeper.getPassword()));
                    return;
                }
                petowner = ownersTable.getPetOwnerByUsername(session.getAttribute("loggedIn").toString());
                if(petowner!=null){
                    response.getWriter().write(ownersTable.databasePetOwnerToJSON(petowner.getUsername(),petowner.getPassword()));
                    return;
                }
                System.out.println("Critical error");
            } catch (SQLException | ClassNotFoundException e) {
                throw new RuntimeException(e);
            }
        }
        else{
            response.setStatus(403);
        }

    }

    @Override
    protected void doPost(HttpServletRequest request, HttpServletResponse response) throws ServletException, IOException {
        String username=request.getParameter("username");
        String password=request.getParameter("password");
        HttpSession session=request.getSession(true);
        EditPetKeepersTable PetKeepers = new EditPetKeepersTable();
        EditPetOwnersTable PetOwners = new EditPetOwnersTable();

        try {
            PrintWriter out = response.getWriter();
            PetKeeper existingPetKeeper=PetKeepers.databaseToPetKeepers(username,password);
            if(existingPetKeeper!=null){
                session.setAttribute("loggedIn",username);
//                session.setAttribute("type","PetKeeper");

                String json = PetKeepers.petKeeperToJSON(existingPetKeeper);
                out.println(json);
                response.setStatus(200);
                return;
            }
            PetOwner existingPetOwner=PetOwners.databaseToPetOwners(username,password);
            if(existingPetOwner!=null){
                session.setAttribute("loggedIn",username);
//                session.setAttribute("type","PetOwner");

                String json = PetOwners.petOwnerToJSON(existingPetOwner);
                out.println(json);
                response.setStatus(200);
                return;
            }
            response.setStatus(403);
        } catch (SQLException | ClassNotFoundException e) {
            throw new RuntimeException(e);
        }
    }
}